#include "DiskWatchWin.h"
#include "../moho/Disk.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include "gpg/Time.h"

namespace Moho {
namespace {
class WindowsDirectory final : public DiskWatchSource {
    disk::WatchApi api;
    HANDLE handle;
    OVERLAPPED read{};
public:
    WindowsDirectory(const char* path,const disk::WatchApi& calls) : api(calls) {
        handle=api.directory(path,FILE_LIST_DIRECTORY,FILE_SHARE_READ|FILE_SHARE_WRITE,
                             nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED|FILE_FLAG_BACKUP_SEMANTICS,nullptr);
    }
    bool Valid() const { return handle!=INVALID_HANDLE_VALUE; }
    ~WindowsDirectory() override { if (Valid()) api.close(handle); }

    bool Start(void* destination,uint32_t capacity) override {
        read={};
        constexpr DWORD flags=FILE_NOTIFY_CHANGE_FILE_NAME|FILE_NOTIFY_CHANGE_DIR_NAME|
                              FILE_NOTIFY_CHANGE_LAST_WRITE;
        return api.start(handle,destination,capacity,TRUE,flags,nullptr,&read,nullptr)==TRUE;
    }
    Result Check(uint32_t& bytes) override {
        DWORD size=0;
        if (api.result(handle,&read,&size,FALSE)) {
            bytes=size;
            return Result::Changed;
        }
        return api.error()==ERROR_IO_INCOMPLETE ? Result::Pending : Result::Failed;
    }
    void Cancel() override {
        // The overlapped structure and its buffer must outlive cancellation,
        // including when teardown runs on another thread.
        api.cancel(handle,&read);
        DWORD size=0;
        api.result(handle,&read,&size,TRUE);
    }
};

std::unique_ptr<DiskWatchSource> OpenDirectory(const char* path) {
    return disk::OpenDirectory(path,{});
}
bool Available(const char* path) { return disk::FileAvailable(path,{}); }
void Log(const char* name) { gpg::LOG_Printf("Watching directory \"%s\"",name); }
void Idle() { Sleep(1); }
} // namespace

std::unique_ptr<DiskWatchSource> disk::OpenDirectory(const char* path,const WatchApi& api) {
    auto directory=std::make_unique<WindowsDirectory>(path,api);
    if (!directory->Valid()) return {};
    return directory;
}

bool disk::FileAvailable(const char* path,const WatchApi& api) {
    const auto name=gpg::STR_Utf8ToWide(path);
    HANDLE file=api.file(name.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file==INVALID_HANDLE_VALUE) return api.error()!=ERROR_SHARING_VIOLATION;
    api.close(file);
    return true;
}

DiskWatchCalls DiskWatchCalls::System() {
    return {OpenDirectory,Available,DISK_Invalidate,Log,gpg::time::GetTicks,Idle,nullptr};
}

CDiskWatchService& CDiskWatchService::Instance() {
    static CDiskWatchService service(DiskWatchCalls::System());
    return service;
}
} // namespace Moho

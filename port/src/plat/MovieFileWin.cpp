#include "../moho/MovieFile.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace Moho {
namespace {
class MovieDisk final : public MovieFileHost {
public:
    void SetPriority(int priority) override { SetThreadPriority(GetCurrentThread(),priority); }
    void* OpenRead(const char* path) override {
        wchar_t wide[MAX_PATH]{};
        if (!MultiByteToWideChar(CP_UTF8,0,path,-1,wide,MAX_PATH)) return nullptr;
        HANDLE file=CreateFileW(wide,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
            nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        return file==INVALID_HANDLE_VALUE ? nullptr : file;
    }
    bool Close(void* file) override { return file && CloseHandle(file); }
    bool Read(void* file,void* target,std::uint32_t bytes,std::uint32_t& got) override {
        DWORD count=0;
        bool ok=file && ReadFile(file,target,bytes,&count,nullptr)!=0;
        got=count;
        return ok;
    }
    std::uint32_t Seek(void* file,std::int32_t offset,unsigned origin) override {
        return file ? SetFilePointer(file,offset,nullptr,origin) : INVALID_SET_FILE_POINTER;
    }
    std::uint64_t Size(void* file) override {
        LARGE_INTEGER length{};
        return file && GetFileSizeEx(file,&length) ? length.QuadPart : 0;
    }
};
} // namespace
MovieFileQueue& MovieFileQueue::Get() {
    static MovieDisk host;
    static MovieFileQueue queue(host);
    return queue;
}
} // namespace Moho

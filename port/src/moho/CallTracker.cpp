#include "CallTracker.h"
#include "gpg/AllocationProfile.h"
#include "gpg/Log.h"
#include "gpg/MemBufferStream.h"
#include <cstring>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace Moho {
namespace {
class WindowsTrackerHost final : public CallTrackerHost {
public:
    Handle CreateMapping(const char* name,unsigned bytes,bool& exists) override {
        auto handle=CreateFileMappingA(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,bytes,name);
        exists=GetLastError()==ERROR_ALREADY_EXISTS;
        return reinterpret_cast<Handle>(handle);
    }
    char* Map(Handle handle,unsigned bytes) override {
        return static_cast<char*>(MapViewOfFile(reinterpret_cast<HANDLE>(handle),FILE_MAP_ALL_ACCESS,0,0,bytes));
    }
    Handle CreateMutexHandle(const wchar_t* name,unsigned& error) override {
        auto handle=CreateMutexW(nullptr,FALSE,name);
        if (!handle) error=GetLastError();
        return reinterpret_cast<Handle>(handle);
    }
    unsigned TryWait(Handle handle) override {
        return WaitForSingleObject(reinterpret_cast<HANDLE>(handle),0);
    }
    void Release(Handle handle) override { ReleaseMutex(reinterpret_cast<HANDLE>(handle)); }
    void Close(Handle handle) override { CloseHandle(reinterpret_cast<HANDLE>(handle)); }
    void Unmap(char* base) override { UnmapViewOfFile(base); }
};
CallTrackerHost& WindowsHost() {
    static WindowsTrackerHost host;
    return host;
}
} // namespace

CallTracker::CallTracker(gpg::AllocationProfiles& profiles,CallTrackerHost* host)
    : mProfiles(profiles),mHost(host ? *host : WindowsHost()) {}
CallTracker::~CallTracker() { Stop(); }

bool CallTracker::Start() {
    Stop();
    mRemaining=0.f;
    OpenMapping();
    unsigned error=0;
    mMutex=mHost.CreateMutexHandle(L"CallTrack",error);
    if (!mMutex) gpg::LOG_Printf("CreateMutex error: %d\n",int(error));
    return mView && mMutex;
}

void CallTracker::OpenMapping() {
    mCapture=std::make_unique<gpg::MemBufferStream>(Capacity);
    bool exists=false;
    mFile=mHost.CreateMapping("rts_call_tracker",Capacity,exists);
    if (!mFile || mFile==~CallTrackerHost::Handle(0)) { mFile=0; return; }
    if (exists) {
        CloseMapping();
        return;
    }
    mView=mHost.Map(mFile,Capacity);
    if (!mView) return;
    std::memset(mView,0,Capacity);
    std::memcpy(mView,&Capacity,4);
}

void CallTracker::CloseMapping() {
    // Keep the mapping base for UnmapViewOfFile. The four-byte offset
    // belongs only to the payload destination.
    if (mView) mHost.Unmap(mView);
    if (mFile) mHost.Close(mFile);
    mView=nullptr;
    mFile=0;
}
void CallTracker::Stop() {
    if (mMutex) mHost.Close(mMutex);
    mMutex=0;
    CloseMapping();
    mCapture.reset();
}

void CallTracker::Tick(float elapsed) {
    if (!mView || !mMutex) return;
    mRemaining-=elapsed;
    if (!(mRemaining<=0.f)) return;
    auto result=mHost.TryWait(mMutex);
    // The original makes the release call even on a timeout.
    struct Unlock {
        CallTrackerHost& host;
        CallTrackerHost::Handle mutex;
        ~Unlock() { host.Release(mutex); }
    } unlock{mHost,mMutex};
    if (result!=WAIT_OBJECT_0) return;
    mRemaining=mInterval;
    mCapture->VirtSeek(gpg::Stream::ModeBoth,gpg::Stream::OriginBegin,0);
    mProfiles.Write(*mCapture);
    mCapture->WriteBlock("END",4);                                             // 0x538bf0
    std::memcpy(mView+4,mCapture->mOutput.mBegin,Capacity-4);
}

} // namespace Moho

#include "../moho/MovieWorker.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <process.h>

namespace Moho {
namespace {
unsigned __stdcall MovieThreadEntry(void* p) {
    return static_cast<MovieWorker*>(p)->Run();
}

class MovieThreads final : public MovieThreadHost {
public:
    void* BeginSuspended(MovieWorker& worker,unsigned size) override {
        unsigned id;
        auto handle=_beginthreadex(nullptr,size,MovieThreadEntry,&worker,CREATE_SUSPENDED,&id);
        return reinterpret_cast<void*>(handle);
    }
    void Priority(void* handle,int value) override { SetThreadPriority(handle,value); }
    void Resume(void* handle) override { ResumeThread(handle); }
    bool Active(void* handle) const override {
        DWORD code=0;
        return GetExitCodeThread(handle,&code) && code==STILL_ACTIVE;
    }
    void SleepFor(unsigned ms) override { Sleep(ms); }
    void Close(void* handle) override {
        WaitForSingleObject(handle,INFINITE);
        CloseHandle(handle);
    }
};
} // namespace
MovieThreadHost& SystemMovieThreads() {
    static MovieThreads threads;
    return threads;
}
} // namespace Moho

#include "calltracker_fixture.h"
#include "../src/moho/CallTracker.h"
#include "gpg/Log.h"
#include "gpg/AllocationProfile.h"

namespace tracker {
struct Native : Moho::CallTrackerHost, gpg::LogTarget {
    gpg::AllocationProfiles profiles;
    Moho::CallTracker tracker{profiles,this};
    std::unique_ptr<gpg::AllocationProfile> thread;

    Native() { gpg::GetLogBuffer()->AddTarget(this); }
    ~Native() override { tracker.Stop(); }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        Check(text=="CreateMutex error: 5\n");
        Error(5);
    }
    Handle CreateMapping(const char* name,unsigned n,bool& exists) override {
        exists=mode==1;
        U file=MapFile(name,n);
        return file==~0u ? ~Handle(0) : file;
    }
    char* Map(Handle file,unsigned n) override { return MapData(file,n); }
    Handle CreateMutexHandle(const wchar_t* name,unsigned& error) override {
        error=5;
        return OpenMutex(name);
    }
    unsigned TryWait(Handle h) override { return Wait(h); }
    void Release(Handle h) override { ReleaseLock(h); }
    void Close(Handle h) override { CloseObject(h); }
    void Unmap(char* p) override { Check(p==memory);std::printf("U "); }
    bool Start() { return tracker.Start(); }
    void Tick(float dt) { tracker.Tick(dt); }
    float Remaining() { return tracker.Remaining(); }
    void Begin() {
        thread=std::make_unique<gpg::AllocationProfile>(profiles,"worker");
        gpg::AllocationProfile::Bind(thread.get());
    }
    void Record(int i) {
        thread->Begin(100+i%3,1);
        gpg::AllocationProfile::Allocate(4096+i*128,7+i%32);
        thread->End(1);
    }
    void End() {
        gpg::AllocationProfile::Bind(nullptr);
        thread.reset();
    }
};
} // namespace tracker

int main(int argc,char** argv) {
    return tracker::Run<tracker::Native>(argc>1 ? std::atoi(argv[1]) : 512);
}

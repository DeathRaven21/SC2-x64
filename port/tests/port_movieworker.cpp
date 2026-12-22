#include "MovieWorker.h"
#include "movieworker_fixture.h"
#include <chrono>
#include <thread>

namespace worker {
struct Host final : Moho::MovieThreadHost {
    void* BeginSuspended(Moho::MovieWorker&,U bytes) override {
        return Begin(bytes)?this:nullptr;
    }
    void Priority(void* p,int v) override { Check(p==this); SetPriority(v); }
    void Resume(void* p) override { Check(p==this); worker::Resume(); }
    bool Active(void* p) const override { Check(p==this); Trace('A',active); return active; }
    void SleepFor(unsigned ms) override { worker::SleepFor(ms); }
    void Close(void* p) override { Check(p==this); Closed(); }
};
struct Native final : Moho::MovieDecodeSource {
    Host host;
    Moho::MovieWorker value{host};
    bool Start(bool empty,int mode) { return value.Start(empty?nullptr:this,mode)!=nullptr; }
    bool Active() const { return value.Active(); }
    bool Running() const { return value.Running(); }
    U Iterations() const { return value.Iterations(); }
    void Stop() { value.Stop(); }
    void Close() { value.Close(); }
    void Run() { Check(value.Run()==0); }
    int Decode() override { return worker::Decode(*this); }
};

// Also verify a real worker can retire and restart without stale callbacks.
// The source only counts invocations. No movie device or files are needed.
static void CheckThread() {
    struct Source final : Moho::MovieDecodeSource {
        std::atomic<int> visits{0};
        int Decode() override { return ++visits<3; }
    } source;
    Moho::MovieWorker w;
    for (int pass=0;pass<3;++pass) {
        source.visits=0;
        Check(w.Start(&source,5)!=nullptr);
        w.Stop();
        for (int i=0;i<1000 && w.Active();++i) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        Check(!w.Active() && !w.Running() && source.visits>=3);
    }
    w.Close();
    Check(!w.Active());
}
} // namespace worker
int main(int argc,char** argv) {
    worker::CheckThread();
    return worker::Run<worker::Native>(argc,argv);
}

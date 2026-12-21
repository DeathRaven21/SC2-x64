#include "allocprofile_fixture.h"
#include "gpg/AllocationProfile.h"
#include "gpg/Stream.h"
#include <thread>
using Profile=gpg::AllocationProfile;
static void Break() { ++breaks; }
static gpg::AllocationProfiles registry(Break);
static std::unique_ptr<Profile> threads[3];

static void Start() {
    threads[0]=std::make_unique<Profile>(registry,"render");
    threads[1]=std::make_unique<Profile>(registry,"sim");
    threads[2]=std::make_unique<Profile>(registry,"");
}
static void Bind(int i) { Profile::Bind(threads[i].get()); }
static void Suspend() { Profile::Suspend(); }
static void Resume() { Profile::Resume(); }
static void Rename(const char* name) { Profile::Rename(name); }
static void Detail(bool value) { Profile::Current()->SetDetailed(value); }
static void Begin(U site,U key) { Profile::Current()->Begin(site,key); }
static void End(U key) { Profile::Current()->End(key); }
static void Alloc(U a,U n) { Profile::Allocate(a,n); }
static void Free(U a,U n) { Profile::Free(a,n); }
static void Finish() {
    Profile::Bind(nullptr);
    for (auto& p : threads) p.reset();
}

static void DumpState() {
    int t=-1;
    for (int i=0; i<3; ++i) {
        auto& p=*threads[i];
        if (&p==Profile::Current()) t=i;
        State(p.Depth(),p.PendingCount(),U(p.LiveCount()),p.Root().bytes,p.Root().name.Data());
        for (U j=0; j<p.Depth(); ++j) {
            const auto& f=p.Scope(j);
            Frame(f.site,U(f.key),f.first,f.bytes,bool(f.node));
        }
        for (U j=0; j<p.PendingCount(); ++j) Event(U(p.Pending(j).address),p.Pending(j).bytes);
    }
    Mark(t,U(registry.EarlyFreeCount()),registry.HasEarlyFree(9),registry.HasEarlyFree(19));
}
static void Snapshot(U bytes) {
    struct Sink final : gpg::Stream {
        bool VirtWrite(const char* bytes,unsigned n) override {
            Check(!Profile::Current());
            return Overflow(mWritePos,mWriteEnd,bytes,n);
        }
    } s;
    Reset(bytes);
    auto* current=Profile::Current();
    s.mWriteStart=s.mWritePos=data;
    s.mWriteEnd=data+capacity;
    registry.Write(s);
    Check(Profile::Current()==current);
    PrintSnapshot(s.mWritePos);
}
static void NativeChecks() {
    gpg::AllocationProfiles capture(Break);
    Profile a(capture), b(capture);
    Profile::Bind(&a);
    const uintptr_t lo=0x12345678, hi=lo+(uintptr_t(1)<<32);
    a.Begin(7,hi);
    Profile::Allocate(lo,60);
    Profile::Allocate(hi,40);
    a.End(hi);
    Check(a.Root().bytes==100 && a.LiveCount()==2);
    std::thread other([&] {
        Check(!Profile::Current());
        Profile::Bind(&b);
        Profile::Free(hi,40);
        Profile::Suspend();
        Profile::Free(lo,60);
        Profile::Resume();
        Check(Profile::Current()==&b);
    });
    other.join();
    Check(Profile::Current()==&a && a.Root().bytes==60 && a.LiveCount()==1);
    Profile::Free(lo,60);
    Check(!a.Root().bytes && !a.LiveCount() && !capture.EarlyFreeCount());
    Profile::Bind(nullptr);
}
int main(int argc,char** argv) {
    NativeChecks();
    return Run(argc>1 ? std::atoi(argv[1]) : 1000);
}

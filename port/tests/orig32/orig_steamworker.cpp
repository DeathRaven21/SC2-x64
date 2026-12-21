#include "statvalues.h"
#include "../steamworker_fixture.h"

namespace worker {
static U Lo(Q q) { return U(q); }
static U Hi(Q q) { return U(q>>32); }
static U& W(U address) { return *reinterpret_cast<U*>(address); }
static uint8_t& B(U address) { return *reinterpret_cast<uint8_t*>(address); }
template<class T> static void* Fn(T p) { return reinterpret_cast<void*>(p); }
static U owner,job;
static bool checking;
static U callbacks[2],network[1],slots[6];
static std::vector<U> failures;
static Q __cdecl Tick() { return ticks; }
static void __cdecl Log(const char*,...) {}
static U __stdcall Thread() { return 101; }
static U __stdcall Wake(U key) {
    VerifyWorker(key==signalId);
    ++wakes;
    return 1;
}
static U __stdcall Notify(U key) {
    VerifyWorker(key==appEvent);
    ++notices;
    return 1;
}
static U __cdecl Networking() { return P(network); }
static U __thiscall Submit(U self,Q id,const char* bytes,U size,U mode) {
    VerifyWorker(self==P(network) && !mode);
    return Transmit(id,bytes,size);
}
static U __thiscall HasData(U self,U* n) {
    VerifyWorker(self==P(network));
    return Available(*n);
}
static U __thiscall Read(U self,char* dst,U cap,U* n,Q* id) {
    VerifyWorker(self==P(network));
    return GetPacket(*id,dst,cap,*n);
}
static U __thiscall Accept(U self,Q id) {
    VerifyWorker(self==P(network));
    Accepted(id);
    return 1;
}
static void __cdecl Add(U cb,U type) {
    VerifyWorker(type==1202 || type==1203);
    auto slot=type-1202;
    VerifyWorker(!callbacks[slot]);
    callbacks[slot]=cb;
    B(cb+4)|=1;
    W(cb+8)=type;
    auto n=Call(W(W(cb)+8),{0,cb});
    VerifyWorker(n==8+slot);
    if (!checking) Registered(type,n);
}
static void __cdecl Remove(U cb) {
    U type=W(cb+8);
    VerifyWorker((type==1202 || type==1203) && callbacks[type-1202]==cb);
    callbacks[type-1202]=0;
    B(cb+4)&=uint8_t(~1);
    if (!checking) Removed(type);
}
static void __stdcall QueueFailure(U cb) {
    VerifyWorker(W(cb)==0x1344124 && W(cb+16)==owner);
    failures.push_back(cb);
    Posted();
}
static U __stdcall Signal() { std::putchar('e'); return signalId; }
static void __stdcall FileTime(Q* p) { *p=epoch*10+7; }
static U __stdcall TryWait(U count,U* signals,U all,U delay,U alertable) {
    VerifyWorker(count==1 && signals[0]==signalId && !all && alertable);
    VerifyWorker(!W(owner+4) && !W(owner+8));
    OnWait(delay);
    return 0;
}
static U __stdcall Reset(U h) {
    VerifyWorker(h==signalId && W(owner+4)==1);
    std::putchar('r');
    return 1;
}
static U __stdcall Event(U,U manual,U state,U) {
    VerifyWorker(manual && !state);
    return 0x37823;
}
static U __stdcall Close(U handle) { VerifyWorker(handle==0x37823); return 1; }
static void* __cdecl Alloc(size_t n) { return std::calloc(1,n); }
static void __thiscall Start(U thread,U param) {
    // Transfer the original bound work item to the deterministic executor.
    VerifyWorker(!param && !job);
    job=W(thread+8);
    VerifyWorker(W(job)==0x13441e0 && W(job+0x20)==0x4ad440);
    W(thread+8)=0;
}
static void __thiscall Destroy(U thread) { VerifyWorker(!W(thread+8)); }
static std::string name;
static void __thiscall ThreadName(const char* text) { name=text; }
static void __cdecl Context(U arg) { VerifyWorker(!arg); }
static U __stdcall SetPriority(U h,int level) {
    VerifyWorker(h==101);
    Priority(name.c_str(),level);
    return 1;
}
static void __cdecl Pump() { VerifyWorker(W(owner+4)==1); OnCallbacks(); }
static void Prepare() {
    HookJump(0xefe00e,Fn(Alloc));
    HookJump(0x415cb0,Fn(Alloc));
    HookJump(0xb81330,Fn(Tick));
    HookJump(0xb7d2b0,Fn(Log));
    HookJump(0xf21edc,Fn(stats32::Format));
    HookJump(0xafe470,Fn(QueueFailure));
    HookJump(0xefcb40,Fn(Start));
    HookJump(0xefd710,Fn(Destroy));
    HookJump(0xb83ba0,Fn(ThreadName));
    HookJump(0x4184a0,Fn(Context));
    SetImport(0x10c5588,Fn(Thread));
    SetImport(0x10c5574,Fn(Thread));
    SetImport(0x10c551c,Fn(SetPriority));
    SetImport(0x10c55b0,Fn(FileTime));
    SetImport(0x10c55b4,Fn(Notify));
    SetImport(0x10c55b8,Fn(Event));
    SetImport(0x10c55bc,Fn(Close));
    SetImport(0x10c5978,Fn(TryWait));
    SetImport(0x10c597c,Fn(Wake));
    SetImport(0x10c5994,Fn(Reset));
    SetImport(0x10c59a8,Fn(Signal));
    SetImport(0x10c5b34,Fn(Add));
    SetImport(0x10c5b38,Fn(Remove));
    SetImport(0x10c5b3c,Fn(Networking));
    SetImport(0x10c5b40,Fn(Pump));
    slots[0]=P(Fn(Submit));
    slots[1]=P(Fn(HasData));
    slots[2]=P(Fn(Read));
    slots[3]=P(Fn(Accept));
    network[0]=P(slots);
    W(0x18ca790)=1000000;
    W(0x18ca794)=0;
    W(0x18ca78c)=floats::Bits(1.e-6f);
    // Also exercise the out-of-line copies of the two callback adapters.
    U dummy[4]{},request[5]{},failure[5]{};
    checking=true;
    VerifyWorker(Call(0x4aedc0,{P(dummy),P(request)})==P(request));
    VerifyWorker(Call(0x4aee70,{P(dummy),P(failure)})==P(failure));
    VerifyWorker(callbacks[0]==P(request) && callbacks[1]==P(failure));
    Call(0x4aeeb0,{P(failure)});
    Call(0x4aee00,{P(request)});
    VerifyWorker(!callbacks[0] && !callbacks[1]);
    checking=false;
}
static void Create() {
    W(0x15277d0)=test&1;
    owner=Call(0x4ae830);
    VerifyWorker(owner && W(owner)==0x1344134 && W(owner+0x18538)==owner);
    VerifyWorker(W(owner+0x1853c)==W(job+0x2c) && W(job+0x28)==owner);
    VerifyWorker(W(owner+0x58)==Lo(epoch) && W(owner+0x5c)==Hi(epoch));
    Call(0x4ae740,{0,owner},{appEvent});
}
static void Session(bool failure,Q id,uint8_t code,bool extended) {
    U record[]={Lo(id),Hi(id),code};
    U cb=callbacks[failure];
    VerifyWorker(cb);
    if (extended) Call(W(W(cb)+4),{0,cb},{P(record),0,0x34567890,0x12});
    else Call(W(W(cb)),{0,cb},{P(record)});
}
static void Connect(Q id) {
    VerifyWorker(Call(0x4ae080,{0,owner},{Lo(id),Hi(id)}));
}
static void Release() { Call(0x4ad230,{0,owner}); }
static void Poll() { Call(0x4ae410,{0,owner}); }
static void RunWorker() {
    Call(W(W(job)+4),{0,job});
    VerifyWorker(!W(owner+4) && W(owner+0x44)==owner+0x40);
}
static void DrainFailures() {
    for (U f:failures) {
        U held=0;
        Call(0x4aeb70,{P(&held),f});
        VerifyWorker(held==f);
        Call(W(W(f)+4),{0,f});
        Call(0x4aeb80,{P(&held)});
    }
    failures.clear();
}
static void Dispose() {
    VerifyWorker(W(W(job+0x2c)+4)==1);
    Call(W(W(job)),{0,job},{1});
    owner=job=0;
}
} // namespace worker
#include "../steamworker_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    worker::Prepare();
    return worker::Run(argc,argv);
}

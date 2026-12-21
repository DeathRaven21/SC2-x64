#include "udp_log.h"
#include "../udpworker_fixture.h"

namespace udp {
namespace worker {
static U job,weak[2],provider,providerSlots[2],control[3],controlSlots[3];
static bool weakFreed=false;
static std::string name;

struct Host final : net32::Host {
    int Startup(uint16_t version) override { return worker::Startup(version); }
    int LastError() override { return worker::LastError(); }
    void Log(const char* text) override { Logging(text); }
    U Socket(int family,int type,int protocol) override {
        return worker::Socket(family,type,protocol)?socketKey:net32::InvalidSocket;
    }
    int Nonblocking(U s,bool on) override { return worker::Nonblocking(s,on); }
    int Bind(U s,U ip,uint16_t port) override { return worker::Bind(s,ip,port); }
    int Close(U s) override { return CloseSocket(s); }
    int EventSelect(U s,void* h,int flags) override { return Select(s,h,flags); }
};
static Host workerHost;

static void __thiscall RegisterProvider(U self,uint16_t port,U* ptr) {
    UDP_CHECK(self==P(&provider));
    Registration(port,ptr[0]!=0);
    if (ptr[0]) {
        UDP_CHECK(W(ptr[0])==0x13454a4 && ptr[1]==W(job+0x30));
        Call(W(W(ptr[0])+4),{0,ptr[0]},{remoteAddress,remotePort,P("\x08xyz"),4});
    } else UDP_CHECK(!ptr[1]);
}
static void __thiscall DestroyControl(U self) {
    UDP_CHECK(self==P(control) && !weakFreed);
    weakFreed=true;
}
static U __stdcall Signal() { return CreateEvent(); }
static void __stdcall FileTime(Q* p) { *p=epoch*10+7; }
static void* __cdecl Alloc(size_t n) { return std::calloc(1,n); }
static int __stdcall Send(U key,const char* data,int count,int flags,const net32::SockAddr* addr,int size) {
    UDP_CHECK(!flags && size==16 && addr->family==2);
    return worker::SendTo(key,data,count,net32::Swap32(addr->address),net32::Swap16(addr->port));
}
static U __stdcall TryWait(U count,U* events,U all,U delay,U alertable) {
    UDP_CHECK(count==1 && *events==wakeEvent && !all && alertable);
    UDP_CHECK(!W(owner+8) && !W(owner+12));
    OnWait(delay);
    return 0;
}
static U __stdcall ResetSignal(U event) {
    UDP_CHECK(event==wakeEvent && W(owner+8)==1);
    ++resets;
    return 1;
}
static U __stdcall Event(U,U manual,U state,U) {
    UDP_CHECK(manual && !state);
    return 0x37823;
}
static U __stdcall CloseHandle(U h) { UDP_CHECK(h==0x37823); return 1; }
static int __cdecl CloseFile(void* handle) { LogClose(handle); return 0; }
static void __thiscall Start(U thread,U param) {
    // Capture the original bound job for deterministic execution.
    UDP_CHECK(!param && !job);
    job=W(thread+8);
    UDP_CHECK(W(job)==0x13454ec && W(job+0x20)==0x4b76a0);
    W(thread+8)=0;
}
static void __thiscall Destroy(U thread) { UDP_CHECK(!W(thread+8)); }
static void __thiscall ThreadName(const char* text) { name=text; }
static void __cdecl Context(U arg) { UDP_CHECK(!arg); }
static U __stdcall SetPriority(U h,int level) {
    UDP_CHECK(h==123);
    Priority(name.c_str(),level);
    return 1;
}
void CheckRuntime() {
    // The two list-node helpers and reference-counted capture variants
    // also occur in exception cleanup paths. Exercise them directly.
    for (U target:{0x4b70f0u,0x4b9480u}) {
        U head[2],entry[2];
        head[0]=head[1]=P(entry);
        entry[0]=entry[1]=P(head);
        Call(target,{P(entry)});
        UDP_CHECK(head[0]==P(head) && head[1]==P(head));
        UDP_CHECK(entry[0]==P(entry) && entry[1]==P(entry));
    }
    for (U target:{0x4b7110u,0x4b7170u,0x4b7250u}) {
        U capture[6]{},copy[3]={0,2,1};
        capture[target==0x4b7170?4:1]=P(copy);
        Call(target,{P(capture)});
        UDP_CHECK(copy[1]==1 && copy[2]==1);
    }
}
void PrepareWorker() {
    Prepare();
    PrepareLog();
    net32::current=&workerHost;
    HookJump(0xefe00e,reinterpret_cast<void*>(Alloc));
    HookJump(0x415cb0,reinterpret_cast<void*>(Alloc));
    HookJump(0xefcb40,reinterpret_cast<void*>(Start));
    HookJump(0xefd710,reinterpret_cast<void*>(Destroy));
    HookJump(0xb83ba0,reinterpret_cast<void*>(ThreadName));
    HookJump(0x4184a0,reinterpret_cast<void*>(Context));
    HookJump(0xf00d0b,reinterpret_cast<void*>(CloseFile));
    SetImport(0x10c5574,reinterpret_cast<void*>(Thread));
    SetImport(0x10c551c,reinterpret_cast<void*>(SetPriority));
    SetImport(0x10c55b0,reinterpret_cast<void*>(FileTime));
    SetImport(0x10c55b8,reinterpret_cast<void*>(Event));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseHandle));
    SetImport(0x10c5978,reinterpret_cast<void*>(TryWait));
    SetImport(0x10c5990,reinterpret_cast<void*>(Send));
    SetImport(0x10c5994,reinterpret_cast<void*>(ResetSignal));
    SetImport(0x10c59a8,reinterpret_cast<void*>(Signal));
    providerSlots[0]=P(reinterpret_cast<void*>(RegisterProvider));
    providerSlots[1]=P(reinterpret_cast<void*>(OnDatagram));
    provider=P(providerSlots);
    controlSlots[2]=P(reinterpret_cast<void*>(DestroyControl));
    control[0]=P(controlSlots);
}
void SetLogging() { EnableLog(logEnabled); }
bool Create() {
    Set<uint8_t>(0x18ca477,0,0);
    Set<uint8_t>(0x18ca496,0,0);
    SetLogging();
    W(0x1527798)=test&1;
    W(0x18ca49c)=(test>>4)%4;
    control[1]=control[2]=1;
    weakFreed=false;
    U handle[]={P(&provider),P(control)};
    if (!ProviderPresent()) handle[0]=handle[1]=0;
    owner=Call(0x4b92e0,{0,0,0,0,0,bindPort},{P(handle)});
    if (!owner) {
        UDP_CHECK(!job && control[1]==1 && control[2]==1);
        return false;
    }
    UDP_CHECK(job && W(owner)==0x1345454 && W(owner+0x18560)==owner);
    UDP_CHECK(W(job+0x28)==owner && W(job+0x2c)==owner && W(owner+0x18564)==W(job+0x30));
    UDP_CHECK(W(owner+0x40)==Lo(epoch) && W(owner+0x44)==Hi(epoch));
    UDP_CHECK(W(owner+0x1855c)==2 && control[1]==1 && control[2]==1+U(ProviderPresent()));
    Call(0x4b36f0,{0,owner},{P(weak)});
    UDP_CHECK(weak[0]==owner && weak[1]==W(job+0x30));
    UDP_CHECK(!Call(0x4ba460,{0,weak[1]},{0}));
    if (ProviderDies()) { --control[1]; --control[2]; }
    Call(0x4b9070,{0,owner},{appEvent});
    return true;
}
void Contact(U ip,uint16_t port) { UDP_CHECK(Call(0x4b87a0,{0,owner},{ip,port})); }
void Stop() { Call(0x4b73f0,{0,owner}); }
void ServiceApp() { Call(0x4b8b50,{0,owner}); }
void RunWorker() {
    Call(W(W(job)+4),{0,job});
    UDP_CHECK(!W(owner+8) && W(owner+0x2c)==owner+0x28);
}
void Dispose() {
    UDP_CHECK(W(weak[1]+4)==1 && !sockets);
    Call(W(W(job)),{0,job},{1});
    UDP_CHECK(!W(weak[1]+4) && W(weak[1]+8)==1 && sockets);
    Call(0x4b71b0,{P(weak)});
    weak[0]=weak[1]=job=owner=0;
    UDP_CHECK(weakFreed==ProviderDies());
}
} // namespace worker
} // namespace udp

#include "../udpworker_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    udp::worker::PrepareWorker();
    udp::worker::CheckRuntime();
    udp::worker::Run(argc>1?unsigned(std::atoi(argv[1])):256);
}

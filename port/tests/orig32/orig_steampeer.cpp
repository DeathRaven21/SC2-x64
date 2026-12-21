#include "statvalues.h"
#include "../steampeer_fixture.h"
#include <fcntl.h>
#include <io.h>

namespace peers {
static U Lo(Q q) { return U(q); }
static U Hi(Q q) { return U(q>>32); }
static U& W(U address) { return *reinterpret_cast<U*>(address); }
template<class T> static T Get(U base,unsigned offset) {
    T result;
    std::memcpy(&result,reinterpret_cast<void*>(base+offset),sizeof(T));
    return result;
}
template<class T> static void Set(U base,unsigned offset,T value) {
    std::memcpy(reinterpret_cast<void*>(base+offset),&value,sizeof value);
}
template<class T> static void* Fn(T p) { return reinterpret_cast<void*>(p); }
static U owner;
static U receiver[3],receiverSlots[1],networkSlots[6],network[1];
static Q __cdecl Tick() { return ticks; }
// The original constructor leaves the dirty byte (+510) untouched until
// the first application write. Give each connection deterministic backing.
static void* __cdecl Allocate(size_t n) {
    if (n==0x14b8) return std::calloc(1,n);
    return std::malloc(n ? n : 1);
}
static void __cdecl Log(const char* fmt,...) {
    if (!dumping && !(logging && std::strncmp(fmt,"NET:",4)==0 &&
        (std::strstr(fmt,"packet log") || std::strstr(fmt,"Packet log")))) return;
    if (std::strstr(fmt,"%TEMP%")) return Line(fmt);
    char text[1024];
    va_list args;
    va_start(args,fmt);
    int n=std::vsnprintf(text,sizeof(text),fmt,args);
    va_end(args);
    Expect(n>=0 && size_t(n)<sizeof(text));
    Line(text);
}
static const char* __cdecl TempEnv(const char* key) {
    Expect(std::strcmp(key,"TEMP")==0);
    return LogTemp();
}
static int __stdcall Hostname(char* dest,int n) { return LogHostname(dest,n); }
static Q __cdecl Clock(void* dest) {
    Expect(!dest);
    return 0x7654321092345678ULL;
}
static U __cdecl WriteLog(const void* p,U size,U n,void* handle) {
    LogWrite(handle,p,size,n);
    return n;
}
static U __stdcall Thread() { return 123; }
static U __stdcall Wake(U key) {
    Expect(key==event);
    ++wakes;
    return 1;
}
static U __cdecl Networking() { return P(network); }
static U failedPacket;
static U __thiscall Submit(U self,Q id,const char* data,U size,U mode) {
    Expect(self==P(network) && !mode);
    if (!Transmit(id,data,size)) {
        failedPacket=P(data)-0x18;
        return 0;
    }
    return 1;
}
static U __thiscall Available(U self,U* n) {
    Expect(self==P(network));
    return HasPacket(*n);
}
static U __thiscall Read(U self,char* data,U cap,U* size,Q* id) {
    Expect(self==P(network));
    return ReceivePacket(*id,data,cap,*size);
}
static U __stdcall Notify(U key) {
    Expect(key==event);
    ++notifications;
    return 1;
}
static U __thiscall State(U self,Q id,char* status) {
    Expect(self==P(network));
    std::memset(status,0,20);
    std::memcpy(status+12,&address,4);
    std::memcpy(status+16,&port,2);
    return Query(id);
}
static void __thiscall Receive(U self,U message,U dispatcher) {
    Expect(self==P(receiver) && dispatcher);
    OnMessage(reinterpret_cast<const char*>(W(message)),W(message+4)-W(message));
}
static void Prepare() {
    HookJump(0xefe00e,Fn(Allocate));
    HookJump(0xb81330,Fn(Tick));
    HookJump(0xb7d2b0,Fn(Log));
    HookJump(0xf00f47,Fn(TempEnv));
    SetImport(0x10c5974,Fn(Hostname));
    HookJump(0xf0124c,Fn(LogOpen));
    HookJump(0xf012b6,Fn(Clock));
    HookJump(0xf01469,Fn(WriteLog));
    HookJump(0xf21edc,Fn(stats32::Format));
    SetImport(0x10c5588,Fn(Thread));
    SetImport(0x10c597c,Fn(Wake));
    SetImport(0x10c5b3c,Fn(Networking));
    SetImport(0x10c55b4,Fn(Notify));
    networkSlots[1]=P(Fn(Available));
    networkSlots[2]=P(Fn(Read));
    networkSlots[0]=P(Fn(Submit));
    networkSlots[5]=P(Fn(State));
    network[0]=P(networkSlots);
    receiverSlots[0]=P(Fn(Receive));
    receiver[0]=P(receiverSlots);
    receiver[1]=receiver[2]=P(receiver+1);
    Set<float>(0x18ca78c,0,1.e-6f);
    Set<Q>(0x18ca790,0,1000000);
}
static void Begin(U compression,int ack,int delay) {
    owner=P(std::calloc(1,0x18540));
    Set<uint8_t>(0x18ca495,0,uint8_t(logging));
    W(owner)=0x1344134;
    W(owner+0x3c)=event;
    for (U head:{owner+0x40,owner+0x48}) W(head)=W(head+4)=head;
    Set(owner,0x58,epoch);
    Set(owner,0x60,origin);
    W(0x15277b8)=ack;
    W(0x15277bc)=delay;
    W(0x15277d0)=compression;
}
static void Basic() {
    U ip=address;
    uint16_t p=port;
    Expect(!Call(0x4a97b0,{0,owner},{ip,p}));
    Expect(!(Call(0x4a97c0,{0,owner},{P(&ip),P(&p)})&255));
    Expect(!Call(0x4a97d0,{0,owner},{ip,p}));
    Call(0x4a97e0,{0,owner},{ip,p});
    Call(0x4ae740,{0,owner},{event});
    Expect(W(owner+0x74)==event);
    U weak[]{1,1};
    Call(0x4a97f0,{0,owner},{P(weak)});
    Show('B',Call(0x4a97a0,{0,owner}),Call(0x4adf90,{0,owner})&65535,ip,U(p),U(!weak[0]&&!weak[1]));
}
static U Incoming(Q id) {
    U p=P(std::calloc(1,0x14b8));
    Expect(Call(0x4a9830,{0,owner},{p,0,Lo(id),Hi(id)})==p);
    return p;
}
static U Connect(Q id,bool accept) {
    return Call(accept ? 0x4ae300 : 0x4ae080,{0,owner},{Lo(id),Hi(id)});
}
static void Register(U p) { Call(0x4a4330,{p+4},{0,256,P(receiver)}); }
static void Reject(Q id) { Call(0x4ae320,{0,owner},{Lo(id),Hi(id)}); }
static void Pending() {
    Q result=0x123456789abcdef0ULL;
    U pending=Call(0x4ae1e0,{0,owner},{P(&result)})&255;
    Show('p',pending,result);
}
static void Inspect(U p) {
    Q id=0;
    Call(0x4a96a0,{0,p},{P(&id)});
    Show('s',id,W(p+0x42c),W(p+0x424),U(Get<uint16_t>(p,0x4a2)),Get<Q>(p,0x4a8),
         W(p+0x514),W(p+0x518)&255,W(p+0xe60)&255,Get<U>(p,0xe00)>>8&255,
         Get<Q>(p,0xe68),Get<Q>(p,0xe80),Get<Q>(p,0x530),Get<Q>(p,0xd20));
    for (U offset:{0xe88u,0xfa8u}) {
        std::array<U,4> value{};
        Call(0xb7fcd0,{0,0,0,0,p+offset,P(value.data())});
        Show('h',value);
    }
}
static void Endpoint(U p) {
    U ip=Call(0x4ae890,{0,p});
    U prt=Call(0x4ae8d0,{0,p})&65535;
    stats32::Text name{};
    Call(0x4aca70,{0,p},{P(&name)});
    Expect(stats32::Take(name).empty());
    Show('a',ip,prt,float(CallF(0x4acaf0,{0,p})));
}
static void Timing(U p,Q t,float latency,int tries,uint16_t seq,bool ack) {
    Set(p,0x440,t);
    Set(p,0xd98,latency);
    float age=float(CallF(0x4acaf0,{0,p}));
    U packet[16]{};
    Set(P(packet),0x10,tries);
    if (ack) {
        Set(P(packet),8,t);
        Set(P(packet),0x1d,seq);
        Call(0x4abb20,{0,0,0,0,p,P(packet)});
    }
    U wait=Call(0x4abaf0,{p},{Lo(t),Hi(t)});
    Show('t',float(CallF(0x4acaa0,{0,p})),age,Call64(0x4aba70,{p,P(packet)}),wait,Get<Q>(owner,0x68));
}
static void Send(U p,U type,const std::string& data) {
    U msg[21]{};
    Call(0x4a93a0,{},{P(msg),type,U(data.size())});
    std::memcpy(reinterpret_cast<void*>(msg[0]+3),data.data(),data.size());
    Call(0x4adfa0,{0,owner},{P(msg),p});
    Call(0x4a9440,{0,0,0,0,P(msg)});
}
static void Dispatch() { Call(0x4ae510,{0,owner}); }
static void Poll() { Call(0x4ae410,{0,owner}); }
static void Close(U p) { Call(0x4ac9a0,{0,p}); }
static void Disconnect(U p) { Call(0x4acbd0,{0,p}); }
static void Drain(U p) {
    std::vector<char> data(16384);
    U n=Call(0xb82880,{0,p+0x4b8},{P(data.data()),U(data.size())});
    Data(data.data(),n);
}
static void Input(U p,const char* data,U n,bool close) {
    U pipe=p+0xda8;
    if (n) Call(0xb82b30,{0,pipe},{P(data),n});
    if (close) Call(0xb82e50,{0,pipe},{2});
}
static void Setup(U p,const Control& c) {
    W(p+0x42c)=c.state;
    Set(p,0x4a0,uint16_t(c.sequence));
    Set(p,0x4b0,uint16_t(c.dataSequence));
    Set(p,0x4b2,uint16_t(c.remoteExpected));
    Set(p,0x4b4,uint16_t(c.expected));
    W(p+0xda4)=c.mask;
    Set(p,0x4a2,uint16_t(c.ack));
    Set(p,0x430,c.send);
    Set(p,0x440,c.receive);
    Set(p,0x448,c.activity);
    Set(p,0x4a8,c.deadline);
    std::memcpy(reinterpret_cast<void*>(p+0x454),c.nonces.data(),64);
}
static void Step(U p) {
    U wait=Call(0x4abc00,{},{p});
    // The original abandons an unlinked packet on submission failure.
    if (failedPacket) {
        Expect(W(failedPacket)==failedPacket && W(failedPacket+4)==failedPacket);
        std::free(reinterpret_cast<void*>(failedPacket));
        failedPacket=0;
    }
    Show('j',wait,W(p+0x42c),W(p+0x4a0)&65535,W(p+0x4b0)&65535,W(p+0x4a0)>>16,
         Get<Q>(p,0x430),Get<Q>(p,0x448),Get<Q>(p,0x4a8),W(p+0x514),W(p+0x510)&255,
         (W(p+0x518)>>8)&255,(W(p+0xe60)>>8)&255,W(p+0xe00)&255,W(p+0x438),Get<Q>(p,0xe70),
         W(owner+0x50),Get<Q>(owner,0x68));
    for (U packet=W(p+0x520);packet!=p+0x51c;packet=W(packet+4))
        Show('u',Get<Q>(packet,8),W(packet+16),U(Get<uint16_t>(packet,0x21)),U(Get<uint16_t>(packet,0x1d)));
    std::array<U,4> value{};
    Call(0xb7fcd0,{0,0,0,0,p+0xee8,P(value.data())});
    Show('H',value);
}
static void FillPool() {
    for (unsigned i=0;i<24;++i) {
        U packet=P(std::calloc(1,0x4c8));
        W(packet)=W(packet+4)=packet;
        Call(0x4ad380,{packet,0,owner});
    }
    Show('F',W(owner+0x50));
}
static void Stats(int n) {
    for (int i=0;i<5;++i) {
        Q time=epoch+i*100;
        Call(0x4a9770,{U(i*51)},{owner,U(i&1),Lo(time),Hi(time)});
    }
    U out[8]{};
    Call(0x4ae790,{0,owner},{P(out),U(n)});
    Show('w',Get<Q>(P(out),16),Get<Q>(P(out),24),(out[2]-out[1])/24);
    for (U p=out[1];p!=out[2];p+=24) Show('r',W(p),Get<Q>(p,8),W(p+16));
    Call(0x4a5260,{0,0,0,0,P(out)});
}
// Exercise the original catch bodies directly. The mapped MSVC exception
// unwinder cannot use the test program's MinGW exception frames.
static const char* __thiscall What(U) { return "inflate failed"; }
__declspec(naked) static void ErrorFrame() {
    asm volatile(
        "pushl %ebp\n"
        "pushl %ebx\n"
        "pushl %esi\n"
        "pushl %edi\n"
        "movl %eax,%ebp\n"
        "call *%edx\n"
        "popl %edi\n"
        "popl %esi\n"
        "popl %ebx\n"
        "popl %ebp\n"
        "ret");
}
static void Error(U mode) {
    U p=Incoming(0x61+mode);
    W(p+0x42c)=3;
    U table[]={0,P(Fn(What))},error=P(table),frame[28]{};
    static const U handlers[]={0x4aacb4,0x4aadc7,0x4aafe2,0x4ab1d8};
    static const U resume[]={0x4aad48,0x4aae21,0x4ab03c,0x4ab250};
    static const U local[]={6,7,5,5};
    frame[20-local[mode]]=P(&error);
    frame[22]=p;
    Expect(Call(P(Fn(ErrorFrame)),{P(frame+20),0,handlers[mode]})==resume[mode]);
    Expect(W(p+0x42c)==5);
    if (mode==0 || mode==3) Expect(W(p+0xe00)&255);
    Show('X',mode,W(p+0x42c));
}
static void Process() {
    Call(0x4ad6f0,{},{owner});
    Show('I',position,notifications,W(owner+0x50),Get<Q>(owner,0x68));
}
static void Service() {
    U wait=Call(0x4adc60,{owner});
    Show('Y',wait,W(owner+0x50),Get<Q>(owner,0x68));
}
static void Clear(U p) {
    Call(0x4a9cc0,{0,p+0xd28});
    Expect(!W(p+0xd90) && !W(p+0xd94));
}
static void Window(U p) {
    U first=W(p+0xd90),last=W(p+0xd94);
    U jitter=first==last ? 0 : CallSSE(0x4aed20,{},{p+0xd28,W(p+0xd98)});
    Show('D',W(p+0x42c),W(p+0x428),Get<Q>(p,0x440),Get<Q>(p,0x498),
         U(Get<uint16_t>(p,0x4b4)),U(Get<uint16_t>(p,0x4b2)),W(p+0xda4),Get<Q>(p,0xe78),
         W(p+0xe00)&255,U(W(p+0xdfc)!=0),W(p+0x4a0)>>16,Get<Q>(p,0x4a8),W(p+0xd98),first,last,jitter);
    Data(reinterpret_cast<const char*>(p+0x474),32);
    for (U q=W(p+0xda0);q!=p+0xd9c;q=W(q+4))
        Show('E',U(Get<uint16_t>(q,0x21)),U(Get<uint16_t>(q,0x1d)));
    for (U q=W(p+0x520);q!=p+0x51c;q=W(q+4))
        Show('U',U(Get<uint16_t>(q,0x21)),U(Get<uint16_t>(q,0x1d)));
    std::array<U,4> value{};
    Call(0xb7fcd0,{0,0,0,0,p+0xf48,P(value.data())});
    Show('R',value);
}
static void Dump() {
    dumping=true;
    Call(0x4ae640,{0,owner});
    dumping=false;
}
static void End() {
    if (W(owner+0x18080)) LogClose(reinterpret_cast<void*>(W(owner+0x18080)));
    Set<uint8_t>(0x18ca495,0,0);
    while (W(owner+0x44)!=owner+0x40) {
        U p=W(owner+0x44)-0x410;
        Call(0x4a9d00,{},{p});
        std::free(reinterpret_cast<void*>(p));
    }
    while (W(owner+0x4c)!=owner+0x48) {
        U packet=W(owner+0x4c);
        Call(0x4acf40,{packet});
        std::free(reinterpret_cast<void*>(packet));
    }
    Expect(receiver[1]==P(receiver+1) && receiver[2]==P(receiver+1));
    Expect(!W(owner+4) && !W(owner+8));
    std::free(reinterpret_cast<void*>(owner));
}
} // namespace peers
#include "../steampeer_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    peers::Prepare();
    return peers::Run(argc,argv);
}

#pragma once
#include "net_socket.h"
#include "../udp_fixture.h"
#include "../udpreceive_fixture.h"

namespace udp {
using Peer=U;
inline U Lo(Q q) { return U(q); }
inline U Hi(Q q) { return U(q>>32); }
inline U& W(U p) { return *reinterpret_cast<U*>(p); }
template<class T> inline T Get(U base,U offset) {
    T value;
    std::memcpy(&value,reinterpret_cast<void*>(base+offset),sizeof value);
    return value;
}
template<class T> inline void Set(U base,U offset,T value) {
    std::memcpy(reinterpret_cast<void*>(base+offset),&value,sizeof value);
}
template<class T> inline void* Fn(T p) { return reinterpret_cast<void*>(p); }

inline U owner;
inline U receiver[3],receiverSlots[1];
inline Q __cdecl Tick() { return ticks; }
inline U __stdcall Thread() { return 123; }
inline U __stdcall Wake(U key) {
    UDP_CHECK(key==wakeEvent);
    ++wakes;
    return 1;
}
inline U __stdcall Notify(U key) {
    UDP_CHECK(key==appEvent);
    ++notices;
    return 1;
}
inline void __thiscall Receive(U self,U message,U dispatcher) {
    UDP_CHECK(self==P(receiver) && dispatcher!=0);
    Received(reinterpret_cast<const char*>(W(message)),W(message+4)-W(message));
}
inline int __stdcall SocketName(U socket,net32::SockAddr* addr,int* size) {
    UDP_CHECK(socket==socketKey && *size==16);
    *addr={2,net32::Swap16(localPort),0,{}};
    return 0;
}
inline struct Host final : net32::Host {
    void Log(const char* text) override { Logging(text); }
    int Startup(uint16_t) override { std::abort(); }
    int LastError() override { return receiveError; }
    U Socket(int,int,int) override { std::abort(); }
    int Nonblocking(U,bool) override { std::abort(); }
    int Bind(U,U,uint16_t) override { std::abort(); }
    int Close(U) override { std::abort(); }
    int EventSelect(U,void*,int) override { std::abort(); }
} host;

inline U failedPacket;
inline int __stdcall SubmitTo(U socket,const char* data,int n,int flags,
                              const net32::SockAddr* addr,int size) {
    UDP_CHECK(flags==0 && size==16 && addr->family==2);
    int result=Submit(socket,data,n,net32::Swap32(addr->address),net32::Swap16(addr->port));
    if (result==-1 && uint8_t(data[0])!=8) {
        UDP_CHECK(protocol==2 && !failedPacket);
        failedPacket=P(data)-0x18;
    }
    return result;
}
inline int __stdcall ReadFrom(U socket,char* data,int capacity,int flags,net32::SockAddr* addr,int* size) {
    UDP_CHECK(*size==16 && !flags);
    U ip=0;
    uint16_t port=0;
    int n=ReadInbound(socket,data,capacity,ip,port);
    *addr={2,net32::Swap16(port),net32::Swap32(ip),{}};
    return n;
}
inline void Prepare() {
    net32::Redirect(host);
    SetImport(0x10c5990,Fn(SubmitTo));
    SetImport(0x10c5998,Fn(ReadFrom));
    Set<float>(0x18ca78c,0,1.e-6f);
    HookJump(0xb81330,Fn(Tick));
    SetImport(0x10c5588,Fn(Thread));
    SetImport(0x10c55b4,Fn(Notify));
    SetImport(0x10c597c,Fn(Wake));
    SetImport(0x10c5970,Fn(SocketName));
    receiverSlots[0]=P(Fn(Receive));
    receiver[0]=P(receiverSlots);
    receiver[1]=receiver[2]=P(receiver+1);
    Set<Q>(0x18ca790,0,1000000);
    U handler=0;
    Call(0x4b3510,{P(&handler)});
    UDP_CHECK(handler==0x1345444);
}
inline void Begin(unsigned protocol,int compression,int ack,int delay,bool debug=false,bool log=false) {
    udp::protocol=protocol;
    W(0x18ca49c)=U(debug);
    Set<uint8_t>(0x18ca497,0,uint8_t(log));
    Reset();
    owner=P(std::calloc(1,0x18568));
    W(owner)=0x1345454;
    W(owner+4)=0x13454a4;
    W(owner+0x18)=socketKey;
    W(owner+0x1c)=wakeEvent;
    for (U head:{owner+0x28,owner+0x30}) W(head)=W(head+4)=head;
    for (U q:{owner+0x5c,owner+0x7c}) {
        W(q)=P(std::malloc(4));
        W(W(q))=q;
    }
    Set(owner,0x40,epoch);
    Set(owner,0x48,origin);
    W(owner+0x1855c)=protocol;
    W(0x1527780)=U(ack);
    W(0x1527784)=U(delay);
    W(0x1527798)=U(compression);
}
inline void Basic() {
    Q id=0xabcde1234567890ULL;
    UDP_CHECK(!Call(0x4b3720,{0,owner},{Lo(id),Hi(id)}));
    UDP_CHECK(!Call(0x4b3740,{0,owner},{Lo(id),Hi(id)}));
    UDP_CHECK(!(Call(0x4b3730,{0,owner},{P(&id)})&255));
    Call(0x4b3750,{0,owner},{Lo(id),Hi(id)});
    Call(0x4b9070,{0,owner},{appEvent});
    UDP_CHECK(W(owner+0x9c)==appEvent);
    U weak[]={1,1};
    Call(0x4b36f0,{0,owner},{P(weak)});
    Show('B',Call(0x4b36e0,{0,owner}),Call(0x4b8730,{0,owner})&65535,id,U(!weak[0]&&!weak[1]));
}
inline Peer Incoming(U ip,uint16_t port) {
    // Two envelope bytes may follow a full-size protocol-3 packet.
    Peer p=P(std::calloc(1,0x14b8+2));
    UDP_CHECK(Call(0x4b3780,{0,owner,0},{p,ip,port})==p);
    return p;
}
inline Peer Connect(U ip,uint16_t port,bool accept=false) {
    return Call(accept?0x4b8a40:0x4b87a0,{0,owner},{ip,port});
}
inline void Reject(U ip,uint16_t port) { Call(0x4b8a50,{0,owner},{ip,port}); }
inline void Pending() {
    U ip=0x12347890;
    uint16_t port=0x4321;
    U result=Call(0x4b8910,{0,owner},{P(&ip),P(&port)})&255;
    Show('p',result,ip,U(port));
}
inline void Register(Peer p) { Call(0x4a4330,{p+4},{0,256,P(receiver)}); }
inline void Inspect(Peer p) {
    Q id=~Q(0);
    Call(0x4b3620,{0,p},{P(&id)});
    Show('s',Call(0x4b3600,{0,p}),Call(0x4b3610,{0,p})&65535,id,W(p+0x42c),W(p+0x424),
         U(Get<uint16_t>(p,0x4a2)),Get<Q>(p,0x4a8),W(p+0x514),W(p+0x518)&255,W(p+0xe60)&255,
         Get<U>(p,0xe00)>>8&255,Get<Q>(p,0xe68),Get<Q>(p,0xe80),Get<Q>(p,0x530),Get<Q>(p,0xd20));
    for (U offset:{0xe88u,0xfa8u}) {
        std::array<U,4> value{};
        Call(0xb7fcd0,{0,0,0,0,p+offset,P(value.data())});
        Show('h',value);
    }
}
inline void Setup(U p,const Control& c) {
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
inline void Step(U p) {
    U wait=Call(0x4b5c00,{},{p});
    // The original abandons an unlinked packet on submission failure.
    if (failedPacket) {
        UDP_CHECK(W(failedPacket)==failedPacket && W(failedPacket+4)==failedPacket);
        std::free(reinterpret_cast<void*>(failedPacket));
        failedPacket=0;
    }
    Show('j',wait,W(p+0x42c),W(p+0x4a0)&65535,W(p+0x4b0)&65535,W(p+0x4a0)>>16,
         Get<Q>(p,0x430),Get<Q>(p,0x448),Get<Q>(p,0x4a8),W(p+0x514),W(p+0x510)&255,
         (W(p+0x518)>>8)&255,(W(p+0xe60)>>8)&255,W(p+0xe00)&255,W(p+0x438),Get<Q>(p,0xe70),
         W(owner+0x38),Get<Q>(owner,0x50));
    for (U packet=W(p+0x520);packet!=p+0x51c;packet=W(packet+4))
        Show('u',Get<Q>(packet,8),W(packet+16),U(Get<uint16_t>(packet,0x21)),U(Get<uint16_t>(packet,0x1d)));
    std::array<U,4> value{};
    Call(0xb7fcd0,{0,0,0,0,p+0xee8,P(value.data())});
    Show('H',value);
}
inline void Service() {
    U delay=Call(0x4b8230,{owner});
    Show('d',delay,W(owner+0x38),Get<Q>(owner,0x50));
}
inline void FillPool() {
    for (unsigned i=0;i<24;++i) {
        U packet=P(std::calloc(1,0x4c8));
        W(packet)=W(packet+4)=packet;
        Call(0x4b75e0,{packet,0,owner});
    }
    Show('F',W(owner+0x38));
}
inline void Timing(Peer p,Q t,float latency,int tries,uint16_t seq) {
    Set(p,0x440,t);
    Set(p,0xd98,latency);
    W(p+0x438)=2100;
    Set(p,0x430,epoch);
    auto age=float(CallF(0x4b6bf0,{0,p}));
    U packet[16]{};
    Set(P(packet),0x10,tries);
    Set(P(packet),8,t);
    Set(P(packet),0x1d,seq);
    Call(0x4b5b20,{0,0,0,0,p,P(packet)});
    U wait=Call(0x4b5af0,{p},{Lo(t),Hi(t)});
    auto now=t;
    U backlog=Call(0x4b5b60,{0,0,0,0,p},{Lo(now),Hi(now)});
    Show('t',float(CallF(0x4b6ba0,{0,p})),age,Call64(0x4b5a70,{p,P(packet)}),
         wait,backlog,W(p+0x438),Get<Q>(owner,0x50));
}
inline void Send(Peer p,U type,const std::string& data) {
    U msg[21]{};
    Call(0x4a93a0,{},{P(msg),type,U(data.size())});
    std::memcpy(reinterpret_cast<void*>(msg[0]+3),data.data(),data.size());
    Call(0x4b3760,{0,owner},{P(msg),p});
    Call(0x4b68d0,{0,p},{P(msg)});
    Call(0x4a9440,{0,0,0,0,P(msg)});
}
inline void Close(Peer p) { Call(0x4b6a40,{0,p}); }
inline void Disconnect(Peer p) { Call(0x4b6cd0,{0,p}); }
inline void Poll() { Call(0x4b8b50,{0,owner}); }
inline void Dispatch() { Call(0x4b8e40,{0,owner}); }
inline void Input(Peer p,const char* bytes,U n,bool end) {
    if (n) Call(0xb82b30,{0,p+0xda8},{P(bytes),n});
    if (end) Call(0xb82e50,{0,p+0xda8},{2});
}
inline void Drain(Peer p) {
    std::vector<char> data(16384);
    U n=Call(0xb82880,{0,p+0x4b8},{P(data.data()),U(data.size())});
    Bytes(data.data(),n);
}
inline void Stats(int n) {
    for (U i=0;i<5;++i) {
        auto t=epoch+i*100;
        Call(0x4b36b0,{i*83},{owner,i&1,Lo(t),Hi(t)});
    }
    U out[8]{};
    Call(0x4b90c0,{0,owner},{P(out),U(n)});
    Show('w',Get<Q>(P(out),16),Get<Q>(P(out),24),(out[2]-out[1])/24);
    for (U p=out[1];p!=out[2];p+=24) Show('r',W(p),Get<Q>(p,8),W(p+16));
    Call(0x4a5260,{0,0,0,0,P(out)});
}
inline U Item(U q,U i) {
    return W(W(q+0x10)+4*((W(q+0x18)+i)%W(q+0x14)));
}
inline void Queue(const std::string& payload,unsigned count) {
    U packet[20]{};
    packet[0]=packet[1]=packet[3]=P(packet+4);
    packet[2]=packet[0]+64;
    char zero=0;
    Call(0x4a4670,{0,0,0,0,P(packet)},{160,P(&zero)});
    Call(0x4b9170,{0,owner+4},{P(packet)});
    UDP_CHECK(packet[0]==P(packet+4) && packet[1]==packet[0]+1 && packet[2]==packet[0]+64 && (packet[4]&255)==8);
    std::string data(1,char(8));
    data+=payload;
    for (unsigned i=0;i<count;++i)
        Call(0x4b91d0,{0,owner+4},{0x76543210u+i,uint16_t(i),P(data.data()),U(data.size())});
    U q=owner+0x5c;
    Show('q',W(q+0x1c));
    for (U i=0;i<W(q+0x1c);++i) {
        U item=Item(q,i),p=W(item);
        Show('i',W(item+4),U(Get<uint16_t>(item,8)));
        Bytes(reinterpret_cast<const char*>(p+0x18),W(p+0x14));
    }
}
inline void __thiscall OnDatagram(U,uint16_t local,U address,uint16_t port,const char* data,U n) {
    Show('n',U(local),address,U(port));
    Bytes(data,n);
}
inline void Nat(bool live) {
    U slots[]={0,P(Fn(OnDatagram))},provider=P(slots);
    U control[]={0,U(live),1+U(live)};
    W(owner+0x20)=P(&provider);
    W(owner+0x24)=P(control);
    for (U i=0;i<3;++i) {
        U p=P(std::calloc(1,0x4c8));
        W(p)=W(p+4)=p;
        W(p+20)=1+i;
        std::memcpy(reinterpret_cast<void*>(p+24),"\x08xy",1+i);
        U item[]={p,0x12345678u+i,i*567};
        Call(0x4b9640,{owner+0x7c},{P(item)});
    }
    Poll();
    Call(0x4b84f0,{owner});
    Show('N',W(owner+0x38),W(owner+0x98));
    UDP_CHECK(control[1]==U(live));
    W(owner+0x20)=W(owner+0x24)=0;
}
// The original decompressor signals failure by C++ exception. Supply the
// catch block with a fixture frame and a deterministic what() string.
inline const char* __thiscall What(U) { return "inflate failed"; }
__declspec(naked) inline void DecoderCatch() {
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
inline void Decoder() {
    Peer p=Incoming(0x04030201,171);
    W(p+0x42c)=3;
    U slots[]={0,P(Fn(What))},error=P(slots),frame[16]{};
    frame[12-5]=P(&error);
    frame[12+2]=p;
    UDP_CHECK(Call(P(Fn(DecoderCatch)),{P(frame+12),0,0x4b5098})==0x4b5110);
    UDP_CHECK(W(p+0x42c)==5 && (W(p+0xe00)&255)==1);
}
inline void Window(U p) {
    U first=W(p+0xd90),last=W(p+0xd94);
    U jitter=first==last ? 0 : CallSSE(0x4aed20,{},{p+0xd28,W(p+0xd98)});
    Show('D',W(p+0x42c),W(p+0x428),Get<Q>(p,0x440),Get<Q>(p,0x498),
         U(Get<uint16_t>(p,0x4b4)),U(Get<uint16_t>(p,0x4b2)),W(p+0xda4),Get<Q>(p,0xe78),
         W(p+0xe00)&255,U(W(p+0xdfc)!=0),W(p+0x4a0)>>16,Get<Q>(p,0x4a8),W(p+0xd98),first,last,jitter);
    Bytes(reinterpret_cast<const char*>(p+0x474),32);
    for (U q=W(p+0xda0);q!=p+0xd9c;q=W(q+4))
        Show('E',U(Get<uint16_t>(q,0x21)),U(Get<uint16_t>(q,0x1d)));
    for (U q=W(p+0x520);q!=p+0x51c;q=W(q+4))
        Show('U',U(Get<uint16_t>(q,0x21)),U(Get<uint16_t>(q,0x1d)));
    std::array<U,4> value{};
    Call(0xb7fcd0,{0,0,0,0,p+0xf48,P(value.data())});
    Show('R',value);
}
inline void ReceiveFailure(U mode) {
    U p=Incoming(0x61+mode,45);
    W(p+0x42c)=3;
    U table[]={0,P(Fn(What))},error=P(table),frame[28]{};
    static const U handlers[]={0x4b4b74,0x4b4c87,0x4b4ea2};
    static const U resume[]={0x4b4c08,0x4b4ce1,0x4b4efc};
    static const U local[]={6,7,5};
    frame[20-local[mode]]=P(&error);
    frame[22]=p;
    UDP_CHECK(Call(P(Fn(DecoderCatch)),{P(frame+20),0,handlers[mode]})==resume[mode]);
    UDP_CHECK(W(p+0x42c)==5 && (mode || (W(p+0xe00)&255)));
    Show('X',mode,W(p+0x42c));
}
inline void Pump(bool natLive=false) {
    U slots[]={0,P(Fn(OnDatagram))},provider=P(slots);
    U control[]={0,U(natLive),1+U(natLive)};
    W(owner+0x20)=P(&provider);
    W(owner+0x24)=P(control);
    Call(0x4b7940,{},{owner});
    Show('I',position,notices,W(owner+0x38),Get<Q>(owner,0x50),W(owner+0x98));
    if (natLive) Poll();
    UDP_CHECK(control[1]==U(natLive));
    W(owner+0x20)=W(owner+0x24)=0;
    AfterInbound();
}
inline void Finish() {
    while (W(owner+0x2c)!=owner+0x28) {
        U p=W(owner+0x2c)-0x410;
        Call(0x4b3bf0,{},{p});
        std::free(reinterpret_cast<void*>(p));
    }
    while (W(owner+0x34)!=owner+0x30) {
        U p=W(owner+0x34);
        Call(0x4b9730,{p});
        std::free(reinterpret_cast<void*>(p));
    }
    for (U q:{owner+0x5c,owner+0x7c}) {
        for (U i=0;i<W(q+0x1c);++i) std::free(reinterpret_cast<void*>(W(Item(q,i))));
        Call(0x4b95a0,{q});
    }
    UDP_CHECK(receiver[1]==P(receiver+1) && receiver[2]==P(receiver+1));
    UDP_CHECK(!W(owner+8) && !W(owner+12));
    std::free(reinterpret_cast<void*>(owner));
    Done();
}
} // namespace udp

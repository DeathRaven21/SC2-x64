#include "net_socket.h"
#include <cstring>

namespace {
using namespace net32;
struct Transport : Host {
    virtual int Broadcast(NetSocket,bool)=0;
    virtual int SendTo(NetSocket,const char*,int,U,uint16_t)=0;
    virtual int ReceiveFrom(NetSocket,char*,int,U&,uint16_t&)=0;
    virtual void* CreateSocketEvent()=0;
    virtual bool ResetSocketEvent(void*)=0;
    virtual bool CloseSocketEvent(void*)=0;
};

#include "../datagram_script.inc"

struct Packet {
    char* begin;
    char* end;
    char* limit;
    char* original;
    char small[64];
};
static_assert(sizeof(Packet)==80);
Fixture& F() { return *static_cast<Fixture*>(current); }

int __stdcall Option(NetSocket s,int level,int opt,const int* value,int size) {
    if (level!=65535 || opt!=32 || *value!=1 || size!=4) std::abort();
    return F().Broadcast(s,true);
}
void* __stdcall Create() { return F().CreateSocketEvent(); }
int __stdcall Reset(void* h) { return F().ResetSocketEvent(h); }
int __stdcall Destroy(void* h) { return F().CloseSocketEvent(h); }
int __stdcall Send(NetSocket s,const char* data,int count,int flags,const SockAddr* dest,int size) {
    if (flags || size!=16 || dest->family!=2) std::abort();
    for (auto b:dest->padding) if (b) std::abort();
    return F().SendTo(s,data,count,Swap32(dest->address),Swap16(dest->port));
}
int __stdcall Receive(NetSocket s,char* data,int count,int flags,SockAddr* from,int* size) {
    if (flags || *size!=16 || from->family || from->address || from->port) std::abort();
    for (auto b:from->padding) if (b) std::abort();
    U address=0;
    uint16_t port=0;
    int n=F().ReceiveFrom(s,data,count,address,port);
    *from={2,Swap16(port),Swap32(address),{}};
    *size=12;
    return n;
}
struct Handler { U* vt; U owner; };
void __fastcall OnDatagram(Handler* handler,U,const Packet* packet,U owner,U a,uint16_t p) {
    if (handler->owner!=owner || packet->original!=packet->small) std::abort();
    F().OnReceive(packet->begin,unsigned(packet->end-packet->begin),
                  unsigned(packet->limit-packet->begin),a,p);
}

void Fixture::Run(uint16_t port,const char* data,unsigned n) {
    Redirect(*this);
    U callbacks[]={P(reinterpret_cast<void*>(&OnDatagram))};
    Handler handler{callbacks,0};
    U s=Call(0x4a7600,{},{port,P(&handler)});
    if (!s) return;
    handler.owner=s;
    auto vt=*reinterpret_cast<U**>(s);
    Packet packet{};
    packet.begin=packet.end=packet.original=packet.small;
    packet.limit=packet.small+64;
    char zero=0;
    Call(0x4a4670,{0,0,0,0,P(&packet)},{n,P(&zero)});
    std::memcpy(packet.begin,data,n);
    Call(vt[1],{0,s},{P(&packet),port});
    Call(vt[2],{0,s},{P(&packet),0x01020304,port});
    Call((test&1)?0x4a7290:0x4a7740,{0,0,0,0,P(&packet)});
    if (packet.begin!=packet.small || packet.end!=packet.begin || packet.limit!=packet.small+64)
        std::abort();
    if (step!=8) {
        std::printf("event=%d ",Call(vt[4],{0,s})!=0);
        std::printf("event=%d ",Call(vt[4],{0,s})!=0);
    }
    Call(vt[3],{0,s});
    Call(vt[3],{0,s});
    if (Call(vt[0],{0,s},{1})!=s) std::abort();
}
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    U base=0;
    Call(0x4a71c0,{0,P(&base)});
    if (base!=0x13427a0 || Call(0x4a71d0,{0,P(&base)},{0})!=P(&base)) std::abort();
    SetImport(0x10c59b4,reinterpret_cast<void*>(&Option));
    SetImport(0x10c5990,reinterpret_cast<void*>(&Send));
    SetImport(0x10c5998,reinterpret_cast<void*>(&Receive));
    SetImport(0x10c59a8,reinterpret_cast<void*>(&Create));
    SetImport(0x10c5994,reinterpret_cast<void*>(&Reset));
    SetImport(0x10c5984,reinterpret_cast<void*>(&Destroy));
    RunTests(argc>1?std::atoi(argv[1]):512);
}

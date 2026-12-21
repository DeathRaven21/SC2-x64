#include "client32.h"
#include "../clientnet_fixture.h"

namespace clients {
struct Wire {
    U slots[9]{0,0,P((void*)Latency),P((void*)Age),P((void*)Send),0,0,P((void*)Disconnect),0};
    U connection[259]{P(slots)};
    float age=5;
    U disconnected=0;
    static inline Wire* wires[2];
    static Wire& Get(U c) {
        if (P(wires[0]->connection)==c) return *wires[0];
        Check(P(wires[1]->connection)==c);
        return *wires[1];
    }
    Wire() { Call(0x4a4220,{0,0,P(connection+1)}); }
    ~Wire() {
        Check(connection[1]==P(connection+1));
        for (int i=3;i<259;++i) Check(!connection[i]);
        Call(0x4a4260,{0,0,0,0,P(connection+1)});
    }
    static float __thiscall Latency(U) { return 1.125f; }
    static float __thiscall Age(U c) { return Get(c).age; }
    static void __thiscall Send(U c,U msg) { Check(!Get(c).disconnected); Message(msg); }
    static void __thiscall Disconnect(U c) { Check(!Get(c).disconnected++); }
};
struct Wires {
    Wire endpoints[2];
    Wires() {
        for (U i=0;i<2;++i) Wire::wires[i]=endpoints+i;
    }
};
struct NetDriver : Wires,Host {
    U handlers[6]{P((void*)Left)};
    U events=P(handlers);
    static void __thiscall Left(U,U client) { std::printf(" left%u",W(client+32)); }
    NetDriver() : Host(3,-1,true) {
        W(0x18f20fc)=0;
        W(m+0x498)=0;
        Call(0x5db7e0,{0,m},{P(&events)});
    }
    void Install() {
        Call(0x5ddf70,{0,m},{P("local"),0,71,1});
        for (U i=1;i<=2;++i) {
            auto name=Nickname(i);
            U* connection=endpoints[i-1].connection;
            U c=Call(0x5de080,{0,m},{P(name.c_str()),i,71+i,i+10,P(connection)});
            Check(C(i)==c && W(c)==0x135f624 && W(c+0x24)==71+i && W(c+0x50)==i+10);
            for (U j=0;j<256;++j)
                Check(connection[3+j]==((j<60 || (j>=110 && j<120)) ? c+0xe8 : 0));
        }
    }
    void Age(U i,float ms) { endpoints[i-1].age=ms; }
    void Route(bool incoming,U i,U type,const std::string& data) {
        U msg[21]{};
        Call(0x4a93a0,{},{P(msg),type,U(data.size())});
        std::memcpy(reinterpret_cast<void*>(msg[0]+3),data.data(),data.size());
        if (incoming)
            std::printf(" got%u",Call(0x4a44a0,{P(msg),0,P(endpoints[i-1].connection+1)})&255);
        else Call(0x5dd940,{0,C(i)},{P(msg)});
        Call(0x4a9440,{0,0,0,0,P(msg)});
    }
    void In(U i,U type,const std::string& data) { Route(true,i,type,data); }
    void Out(U i,U type,const std::string& data) { Route(false,i,type,data); }
    void Test() { std::printf(" check%u",Call(0x5dfd80,{0,m})&255); }
    void Dump() { Call(0x5e0180,{0,m}); }
    void AddRequests(U first) {
        for (U i=0;i<3;++i) Call(0x5dc6b0,{C((first+i)%3),0,C(2)},{i+17});
    }
    void Trace() {
        std::printf(" last%u",W(0x18f20fc));
        for (U i=1;i<=2;++i) {
            U c=C(i);
            auto& w=endpoints[i-1];
            Check(Call(0x5db6e0,{0,c})==(w.disconnected ? 0 : P(w.connection)));
            std::printf(" c%u:%u,%u,%u,%u,%u,%u,%u,%.3f,%.6f",i,w.disconnected,Byte(c+0x54),
                Byte(c+0xcc),W(c+0xac),W(c+0xe0),W(W(c+0xbc)+4*i),(W(c+0xd8)-W(c+0xd4))/8,
                CallF(0x5dd800,{0,c}),CallF(0x5dd8a0,{0,c}));
        }
    }
    void History() {
        U s[8]{};
        Call(0x5df850,{0,m},{P(s),125});
        for (U p=s[1];p!=s[2];p+=24) Hist(W(p),W(p+8),W(p+16));
        Call(0x4a5260,{0,0,0,0,P(s)});
    }
};
static int __cdecl IgnoreExit(void*) { return 0; }
} // namespace clients
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    HookJump(0xefdfec,(void*)clients::IgnoreExit);
    auto result=clients::Network<clients::NetDriver>(argc>1?std::atoi(argv[1]):256);
    if (clients::W(0x1937214)&2) Call(0x10a1d50);
    if (clients::W(0x1937214)&1) Call(0x10a1d90);
    return result;
}

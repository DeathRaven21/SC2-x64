#include "client32.h"
#include "../clientflow_fixture.h"

namespace clients {
struct Receiver {
    U table[1]{P((void*)Receive)};
    U self[3]{P(table),P(self+1),P(self+1)};
    ~Receiver() { Call(0x4a44c0,{},{P(self)}); }
    static void __thiscall Receive(U self,U msg,U dispatcher) {
        Check(W(dispatcher+8+4*Byte(W(msg)))==self);
        std::printf(" rx");
        Message(msg);
    }
};
struct FlowDriver : Host {
    Receiver receiver;
    U table[29];
    U slots[6]{P((void*)Left),P((void*)Request),P((void*)Data),P((void*)GameSpeed),
               P((void*)Waiting),P((void*)Resume)};
    U events=P(slots);
    static inline bool signaled=false;
    static int __stdcall Signal(U e) { Check(e==71); signaled=true; return 1; }
    static void __thiscall Left(U,U c) { std::printf(" left%u",W(c+32)); }
    static void __thiscall Request(U,U target,U from) { std::printf(" request%u/%u",W(target+32),W(from+32)); }
    static void __thiscall Data(U,U client,U memory) {
        Payload(W(client+32),reinterpret_cast<const char*>(W(memory+8)),W(memory+12)-W(memory+8));
    }
    static void __thiscall GameSpeed(U,U c,int speed) { std::printf(" speed%u=%d",W(c+32),speed); }
    static void __thiscall Waiting(U,U what) { std::printf(" wait(%s)",WaitText(what).c_str()); }
    static void __thiscall Resume(U) { std::printf(" resume"); }
    static void __thiscall Broadcast(U m,U msg) {
        Message(msg);
        Call(0x5de830,{0,m},{msg});
    }
    FlowDriver(U n,bool changes) : Host(n,3,changes) {
        W(0x18f20fc)=0;
        SetImport(0x10c55b4,(void*)Signal);
        std::memcpy(table,reinterpret_cast<void*>(W(m)),sizeof table);
        table[17]=P((void*)Broadcast);
        W(m)=P(table);
        Call(0x5db7e0,{0,m},{P(&events)});
        Call(0x4a4330,{m+4},{0,50,P(receiver.self)});
        for (U i=0;i<n;++i) {
            auto name=Nickname(i);
            U c=Call(i?0x5de180:0x5ddf70,{0,m},{P(name.c_str()),i,42+i,100+i});
            Check(c==C(i));
        }
        Check(Call(0x5db7d0,{0,m})==C(0));
        Check(!CallF(0x5db490,{0,C(0)}) && !CallF(0x5db4a0,{0,C(0)}) && !Call(0x5db4b0,{0,C(0)}));
        Call(0x5df0b0,{0,m},{71});
        signaled=false;
    }
    void Send(U i,U type,const std::string& data) {
        U msg[21]{};
        Call(0x4a93a0,{},{P(msg),type,U(data.size())});
        std::memcpy(reinterpret_cast<void*>(msg[0]+3),data.data(),data.size());
        if (!i) Call(0x5dcd60,{0,C(0)},{P(msg)});
        else Call(0x5db9c0,{0,P(msg)},{C(i)});
        Call(0x4a9440,{0,0,0,0,P(msg)});
    }
    void Ready() { Call(0x5de340,{0,m}); }
    void Speed(int v) { Call(0x5de440,{0,m},{U(v)}); }
    void Notify() { Call(0x5dfbd0,{0,m}); }
    void EjectOthers() { Call(0x5dfc50,{0,m}); }
    void DumpLocal() { Call(0x5dce00,{0,C(0)},{0}); }
    void Dispatch(U beat) {
        Check(W(m+0x488)>=beat);
        Call(0x5df390,{0,m},{beat});
        Trace();
    }
    void Delay(float ms) { *reinterpret_cast<float*>(0x152770c)=ms; }
    void Step(U elapsed) {
        ticks+=elapsed;
        Call(0x5deaf0,{0,m});
        Trace();
    }
    void Trace() {
        Check(!Byte(m+0x18510));
        std::printf(" %u%u/%u,%u,%u,%u,%u,%u,%u,%u,%u",Byte(m+0x481),unsigned(signaled),
            W(m+0x484),W(m+0x488),W(m+0x48c),W(m+0x490),W(m+0x43c),W(m+0x450),
            W(m+0x1850c),W(m+0x49c),W(0x18f20fc));
        signaled=false;
        for (U i=0;i<n;++i) {
            U c=C(i);
            std::printf(" c%u%u%u-%u,%u,%u,%u,%u,%u,%u",Byte(c+0x54),Byte(c+0xcc),Byte(c+0xcd),
                W(c+0x50),W(c+0xac),W(c+0xb0),W(c+0xb4),W(c+0xc8),W(c+0xe0),Call(0x4012e0,{},{c+0x30}));
            for (U j=0;j<n;++j) std::printf(",%u",W(W(c+0xbc)+4*j));
        }
    }
};
} // namespace clients
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    return clients::Flow<clients::FlowDriver>(argc>1 ? std::atoi(argv[1]) : 256);
}

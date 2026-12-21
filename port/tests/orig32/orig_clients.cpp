#include "client32.h"
namespace clients {
struct Driver : Host {
    U vtable[29],events[1],handlers[6]{};
    static void __thiscall Broadcast(U manager,U message) {
        Message(message);
        Call(0x5de830,{0,manager},{message});
    }
    static void __thiscall RequestCallback(U,U target,U from) {
        std::printf(" req%u,%u",W(target+32),W(from+32));
    }
    static void __thiscall SpeedCallback(U,U c,int speed) {
        std::printf(" speed%u,%d",W(c+32),speed);
    }
    static void __thiscall Send(U,U msg) { Message(msg); }
    Driver(U n,int speed,bool changes) : Host(n,speed,changes) {
        std::memcpy(vtable,reinterpret_cast<void*>(W(m)),sizeof vtable);
        vtable[17]=P((void*)Broadcast);
        W(m)=P(vtable);
        handlers[1]=P((void*)RequestCallback);
        handlers[3]=P((void*)SpeedCallback);
        *events=P(handlers);
        Call(0x5db7e0,{0,m},{P(events)});
        Check(W(m+0x41c)==P(events));
    }
    U Bits(U x) { return Call(0x5db0f0,{0,x}); }
    void Add(const std::string& name,U i,U id,U source) {
        auto c=Call(0x5de180,{0,m},{P(name.c_str()),i,id,source});
        Check(c==C(i) && W(c)==0x135f54c);
        Check(W(c+0x20)==i && W(c+0x24)==id && name==String(c+4));
        Check(Call(0x5db3b0,{0,c})==c+0x30 && W(c+0x50)==source);
        Check(Call(0x401460,{~0u,0,0,0,0,c+0x30})==source);
        Check((W(c+0xc0)-W(c+0xbc))==n*4);
        Check(!CallF(0x5db3f0,{0,c}) && !CallF(0x5db400,{0,c}) && !Call(0x5db420,{0,c}));
    }
    void Initial(U count) {
        Check(!C(count) && !C(~0u) && !Call(0x5db7d0,{0,m}));
        U weak[2]{1,1};
        Check(Call(0x5db760,{0,m},{P(weak)})==P(weak) && !weak[0] && !weak[1]);
        for (U i=0;i<count;++i) Check(Call(0x5de300,{0,m},{100+i%5})==C(i%5));
        Check(!Call(0x5de300,{0,m},{99}));
        Check(W(m+0x448)-W(m+0x444)==n*4);
        for (U i=0;i<n;++i) Check(!W(W(m+0x444)+4*i));
        Trace(0);
    }
    void Ready() { Call(0x5de340,{0,m}); }
    void Request(U i,U from,U b) { Call(0x5df7d0,{i,C(from),0,0,m},{b}); }
    void Remove(U i,U from) { Call(0x5dc8f0,{0,0,0,0,0,C(i)},{C(from)}); }
    void Eject(U i) { Call(0x5dc610,{0,C(i)}); }
    void Trace(U i) {
        U c=C(i),queued=0,remote=0,available=0,after=0;
        Check(Call(0x5dc4d0,{0,c},{P(&queued)})==P(&queued));
        Check(Call(0x5dc570,{0,c},{P(&remote)})==P(&remote));
        Check(Call(0x5dc5c0,{0,c},{P(&available)})==P(&available));
        Check(Call(0x5dc770,{P(&after),0,c})==P(&after));
        U a=Call(0x5dc520,{0,c});
        Check(a==c+0xb8);
        std::printf(" %u:%u%u%u %d %u/%u/%u/%u %u",i,Call(0x5dc3e0,{0,c})&255,
            Byte(c+0x54),Byte(c+0xcd),int(Call(0x5dc960,{0,c})),queued,remote,available,after,
            W(W(a+4)+4*i));
        U list[6]{};
        list[0]=list[1]=list[3]=P(list+4); list[2]=P(list+6);
        for (int pass=0;pass<2;++pass) Call(0x5dc7c0,{0,c},{P(list)});
        for (U p=list[0];p!=list[1];p+=4) std::printf(",%u",W(W(p)+0x20));
        if (list[0]!=list[3]) std::free(reinterpret_cast<void*>(list[0]));
    }
    void Clients(U count,bool dump) {
        for (U i=0;i<count;++i) Trace(i);
        if (dump) Call(0x5dcd40,{0,C(0)},{0});
    }
    void Gates(U test) {
        std::printf(" %u:%u%u%u %d",test,Call(0x5df1b0,{},{m,test})&255,
            Call(0x5df230,{m},{test})&255,Call(0x5df2a0,{},{m,test})&255,
            int(Call(0x5de590,{0,m})));
        for (U i=0;i<n;++i)
            std::printf("%u%u",Call(0x5dbf00,{C(i)},{test})&255,Call(0x5dbe70,{},{C(i),test})&255);
    }
    void Messages(U k) {
        U c=C(0),table[17]{};
        std::memcpy(table,reinterpret_cast<void*>(W(c)),sizeof table);
        table[7]=P((void*)Send);
        W(c)=P(table);
        std::string text(k%123,char(k));
        U payload[4]={0,0,P(text.data()),P(text.data()+text.size())};
        Call(0x5dc430,{0,c},{P(payload)});
        W(c)=0x135f54c;
        Call(0x5de440,{0,m},{U(-2)});
        Call(0x5de720,{0,m},{U(-4)});
        for (U i=n;i--;) Call(0x5de6e0,{m,0,2,0,C(i),i+5});
        Call(0x5de6e0,{m,0,1,0,C(0),4});
        std::printf(" %d %u",int(Call(0x5de690,{0,m})),MBeat(0x5df2f0));
    }
    void Stats() {
        Call(0x5df0b0,{0,m},{71});
        Check(W(m+0x4a4)==71);
        ticks+=2048;
        Check(Call64(0x5de910,{0,0,0,0,m})==2098765);
        Check(Call64(0x5de910,{0,0,0,0,m})==2098766);
        Call(0x5df900,{0,0,0,0,m},{1,123});
        U s[8]{};
        Check(Call(0x5df850,{0,m},{P(s),500})==P(s));
        Check(s[2]-s[1]==24 && W(s[1])==1 && W(s[1]+16)==123 && s[4]==1500000 && s[6]==2000000);
        Call(0x4a5260,{0,0,0,0,P(s)});
    }
};
} // namespace clients

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    return clients::Run<clients::Driver>(argc>1 ? std::atoi(argv[1]) : 512);
}

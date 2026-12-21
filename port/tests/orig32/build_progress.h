#pragma once
#include "script_task.h"
#include "unit_runtime.h"
#include "entity_catch.h"
#include "../buildprogress_fixture.h"

namespace buildprogress {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline U __thiscall Value(U p) { return p+4; }
inline void String(U p,const char* txt) {
    U n=std::strlen(txt);Check(n<16);
    std::memcpy(reinterpret_cast<void*>(p+4),txt,n+1);
    Word(p+0x14)=n;Word(p+0x18)=15;
}

struct Rules {
    U* vt;
    U methods[51]{},cat[categoryCount][10]{};
    static U __thiscall Lookup(Rules* r,const char* key) { return P(r->cat[Category(key)]); }
    Rules(const Sample& s):vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        for (U j=0;j<categoryCount;++j) {
            cat[j][4]=P(s.masks+j);cat[j][5]=cat[j][4]+4;
        }
    }
};
struct Army {
    U* vt;
    U body[0x310/4]{},methods[48]{},stats[11]{},econ[33]{},brain[62]{};
    static U __thiscall GetBrain(Army* a) { return P(a->brain); }
    static U __thiscall GetStats(Army* a) { return P(a->stats); }
    static U __thiscall GetEconomy(Army* a) { return P(a->econ); }
    explicit Army(U s):vt(methods) {
        methods[7]=P(reinterpret_cast<void*>(GetBrain));
        methods[9]=P(reinterpret_cast<void*>(GetEconomy));
        methods[21]=P(reinterpret_cast<void*>(GetStats));
        Check(Call(0x80ae40,{},{P(stats),0})==P(stats));
        Call(0x8a2f60,{P(econ)});econ[0]=s;econ[1]=0;
    }
    ~Army() {
        Call(0x8a31b0,{0,P(econ)});
        Call(0x8119a0,{0,0,0,0,P(stats)+0x20});Call(0x80af00,{P(stats)+0x14});Call(0x80aed0,{0,0,0,0,P(stats)});
    }
};
struct Original {
    script32::State vm;
    unit32::Unit builder,actor,guards[3];
    U n;
    U sim[0xb70/4]{},s=P(sim),b=builder.Obj(),t=actor.Obj();
    U bp[5][0x900/4]{};
    U command[0x150/4]{},queue[11]{},weak[2]{P(command)+4},guardsList[4]{},upgrades[8]{};
    U deposit[5]{3,5,7,9,1},resources[5]{0x135fabc,0,P(deposit),P(deposit)+20,P(deposit)+20};
    U vt[3]{0,0,P(reinterpret_cast<void*>(Value))},var[2]{P(vt)},values[1]{P(var)};
    U helper[16]{},p=P(helper),exclusion=2;
    Army army{s};
    U armies[1]{P(&army)};
    Rules rules;
    bool repair,closed=false;
    explicit Original(const Sample& q):n(q.n),rules(q),repair(q.repair) {
        Call(0x4fb060,{},{t+8});unit32::SetupEntity(t+8,true);
        Call(0x4fb060,{},{b+8});unit32::SetupEntity(b+8,true);
        Check(!vm.Run(script));
        if (n%19==2) Check(!vm.Run("builder.OnStopBuild=nil"));
        scripttask32::Attach(vm,t+8,"actor");scripttask32::Attach(vm,b+8,"builder");
        Word(s+0x9fc)=P(values);Word(s+0xa00)=P(values)+4;Word(0x18dd01c+12)=0;
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        Word(s+0x938)=P(armies);Word(s+0x93c)=P(armies)+4;
        Word(s+0x8cc)=P(&rules);Word(s+0x8d4)=P(resources);
        for (U j=0;j<5;++j) {
            U u=j==0?b:(j==1?t:guards[j-2].Obj());
            Word(u+0x1ac)=s;Word(u+0x1b0)=P(&army);Word(u+0x19c)=P(bp[j]);
            bp[j][0]=0x135aef0;bp[j][0x5c/4]=j;
            if (j>=2) {
                guardsList[j-1]=u+8;
                Word(u+0x318)=(j==3 || (n&(4u<<(j-2))))?32:0;
            }
        }
        String(P(bp[1])+8,"UnitID");
        if (q.related) { Word(t+0x774)=b+4;Word(b+4)=t+0x774; }
        Word(t+0x154)=Word(b+0x154)=1;
        Word(t+0x94)=Bits(q.progress*101);Word(t+0x98)=Bits(101);
        Word(t+0xdc)=Bits(q.progress);Byte(t+0x18c)=q.building;
        Byte(t+0x18d)=n%13==4;Word(t+0x318)=1<<20;
        Byte(b+0x18d)=n%17==3;Word(b+0x318)=n&8?65536:0;
        String(P(upgrades)+4,"unitid");Word(b+0x600)=P(upgrades);Word(b+0x604)=P(upgrades)+32;
        Word(b+0x828)=Bits(q.fraction);
        Word(b+0x75c)=P(queue);queue[4]=P(weak);queue[5]=P(weak)+8;
        command[0xe8/4]=Bits(55);command[0xec/4]=Bits(85);
        bp[1][0x504/4]=Bits(q.time);bp[0][0x374/4]=Bits(q.delay);
        if (q.excluded) { bp[0][0x3b8/4]=P(&exclusion);bp[0][0x3bc/4]=P(&exclusion)+4; }
        U v=b+0x690;
        Word(v+0x30)=Bits(q.decay);Word(v+0x68)=Bits(q.rate);Word(v+0x70)=Bits(q.rateBonus);
        Word(v+0x8c)=Bits(q.scale);
        guardsList[0]=b+8;
        Word(b+0x7b8)=P(guardsList);Word(b+0x7bc)=P(guardsList)+16;
    }
    ~Original() {
        Call(0x4fb400,{},{t+8});Call(0x4fb400,{},{b+8});
    }
    void Assign(bool live) { Call(0x799c50,{0,live?t+8:0,0,0,0,b}); }
    void Power(float base,int exponent) { Show(Bits(float(CallF(0x66dc30,{},{Bits(base),U(exponent)})))); }
    void Open(const Sample& q) {
        if (repair) Call(0x6bfbf0,{p,b});
        else {
            Check(Call(0x6befb0,{0,0,0,0,0,P(q.mode)},{p,b})==p);
            helper[4]=Bits(q.bonus);
            U other[4]{1,2,4,7};
            for (U i=0;i<4;++i) {
                bp[1][0x7b0/4]=i;
                Show(Call(0x6bef20,{0,p,P(deposit)},{P(bp[1])})&255);
                Show(Call(0x6bef20,{0,p,P(other)},{P(bp[1])})&255);
            }
        }
        Check(helper[0]==b && helper[1]==s);
    }
    void Start(bool go) {
        if (repair) Call(0x6c0100,{0,go?t:0},{p,n%3==1?b:t});
        else Call(0x6bf560,{},{p,go?t:0});
    }
    bool Step(U tick) {
        Byte(b+0x363)=!tick && (n&4);Byte(b+0x365)=tick==1 && (n&8);
        return (Call(repair?0x6c0800:0x6bfa30,{p})&255)!=0;
    }
    void Stop(bool success) { Call(repair?0x6bfe70:0x6bf2c0,{},{p,success}); }
    void Close() { Call(repair?0x6bfc20:0x6bf050,{},{p});closed=true; }
    void State() {
        if (helper[0] && !closed && !repair) {
            Show(Call(0x6beef0,{0,p})&255);Show(Byte(p+0x3c));Show(helper[5]);
            Show(helper[6]);Show(helper[7]);
        } else if (helper[0] && !closed) {
            Show(helper[2]!=0);Show(Byte(p+0x14));Show(helper[4]);
        }
        Show(Word(b+0x78c)==t+12);Show(Byte(b+0x9b2));Show(Word(b+0x330));
        Show(upgrades[0]);Show(Word(b+0x318));Show(Word(t+0x318));Show(Word(t+0x31c));
        Show(Word(t+0xdc));Show(Word(t+0x94));
    }
    void Trace() {
        Show(army.econ[14]);Show(army.econ[15]);Check(!vm.Top());
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace buildprogress

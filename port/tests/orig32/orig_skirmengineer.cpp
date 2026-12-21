#include "skirm_idle.h"
#include "skirm_resource.h"
#include "statvalues.h"
#include "../skirmengineer_fixture.h"

namespace skirmengineer {
using namespace platoon32;
struct Original : skirmidle::Original {
    U spec[0xe8/4]{},building[0x528/4]{},construction[13]{};
    skirmidle::Node sentinel,entry;
    stats32::Text names[4]{};
    skirmres::Original budget;
    static U __thiscall Self(U obj) { return obj; }
    explicit Original(Case c) : skirmidle::Original({c.i}) {
        world.sim.data[0x8f0/4]=P(construction);
        sentinel.left=sentinel.right=sentinel.parent=&entry;
        entry.left=entry.right=entry.parent=&sentinel;entry.nil=0;
        stats32::Init(entry.key,"Solar"); entry.value=P(building);
        construction[10]=P(&sentinel);construction[11]=1;
        building[0x520/4]=Bits(c.Energy());building[0x524/4]=Bits(c.Mass());
        spec[0]=P(bpVT);
        bpVT[5]=P(reinterpret_cast<void*>(Self));
        spec[0x20/4]=spec[0xe0/4]=15;
        Assign(P(spec)+8,"Build");
        Assign(P(spec)+0xc8,"Solar");
        spec[0x64/4]=c.Announce();spec[0x68/4]=c.Storage();
        spec[0xb4/4]=c.Plan();spec[0xe4/4]=c.Startup();
        spec[0xbc/4]=P(names);spec[0xc0/4]=P(names+c.Count());
        for (U j=0;j<c.Count();++j) stats32::Init(names[j],c.Id(j));
        item[0]=0x138b33c; item[0x48/4]=P(spec);
        item[0x3c/4]=15;
        Assign(P(item)+0x24,c.BaseFound() ? "Home":"Away");
        item[0x60/4]=3;
        strategy[0x7c/4]=budget.m;strategy[0xf4/4]=4;
        U unit=units[0].Obj();
        Word(unit+0x690+0x84)=Bits(c.Cost(0));
        Word(unit+0x690+0x88)=Bits(c.Cost(1));
        if (!c.HasBp()) Word(unit+0x19c)=0;
        for (U r:{0,1}) {
            if (c.Storage()<8) budget.Add(c.Storage(),r,.5f,-1.f);
            budget.Credit(c.Balance(r),c.Storage(),r);
            budget.Credit(3.75f,8,r);
        }
    }
    ~Original() {
        for (U j=0;j<Case{trial.i}.Count();++j) Call(0x4034a0,{0,P(names+j)});
    }
    void Defaults() {
        Value(Call(0x947740,{0,P(item)},{units[0].Obj()})&255);
        Call(0x947750,{0,P(item)},{units[0].Obj(),P(&self)});
    }
    void Test() { Value(Call(0x948310,{0,P(item)},{units[0].Obj()})&255); }
    void Perform() { Call(0x9483f0,{0,P(item)},{units[0].Obj(),P(&self)}); }
    void Trace() {
        Dump();
        Value(item[0x60/4]);Value(strategy[0xf4/4]);Value(budget.manager[7]);
        for (U r:{0,1}) {
            Value(CallSSE(0x954f00,{0,units[0].Obj(),0,0,budget.m},{r}));
            Value(CallSSE(0x955bd0,{budget.m},{spec[0x68/4],r}));
            Value(CallSSE(0x955bd0,{budget.m},{8,r}));
        }
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107eb90);Call(0x107ed30);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    return skirmengineer::Cases<skirmengineer::Original>(argc,argv);
}

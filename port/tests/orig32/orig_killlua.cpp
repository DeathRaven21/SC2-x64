#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../killlua_fixture.h"

namespace killlua {
using namespace aibrain32;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static void Text(U p,const char* value) {
    std::strcpy(reinterpret_cast<char*>(p+4),value);
    Word(p+0x14)=U(std::strlen(value));Word(p+0x18)=15;
}
struct Rules {
    U* vt;
    U slots[51]{},category[8]{},bits=0;
    static U __thiscall Lookup(Rules* self,const char* name) {
        Check(!std::strcmp(name,"BENIGN"));
        return P(self->category);
    }
    Rules():vt(slots) {
        slots[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Original {
    script32::State vm;
    Sim sim;
    Rules rules;
    Brain one,two;
    Army home{one,sim},away{two,sim};
    unit32::Unit victim,source;
    unit32::Entity plain;
    U v=victim.Entity(),s=source.Entity(),p=plain.Obj();
    U target[32]{},shooter[32]{},stats[4]{},child=v;
    static void __thiscall Kill(U who,U by,const char* reason,float ratio) {
        Received(by!=0,reason,ratio);
        Byte(who+0x185)=1;
    }
    explicit Original(const Trial& t) {
        Apply(vm);
        blueprint32::Run(vm,init);
        for (U e:{v,s,p}) {
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,e!=p);
            scripttask32::Attach(vm,e,e==v?"victim":e==s?"source":"plain");
            Word(e+0x1a4)=P(&sim);
        }
        sim.data[0x8cc/4]=P(&rules);
        home.data[2]=2;away.data[2]=5;
        Word(v+0x1a8)=t.noArmy?0:P(&home);
        Word(s+0x1a8)=t.owner?P(t.same?&home:&away):0;
        Word(p+0x1a8)=P(&away);
        Word(v+0x194)=P(target);Word(s+0x194)=P(shooter);
        Text(P(target)+8,"victim");Text(P(shooter)+8,"source");
        rules.bits=t.benign;
        Byte(v+0x184)=t.building;
        Byte(v+0x185)=Byte(p+0x185)=t.dead;
        Byte(v+0x2b5)=t.trackTarget;Byte(s+0x2b5)=t.trackBy;
        Text(v+0x288,"Victim");Text(s+0x288,"Attacker");
        Call(0x40b650,{0,0,0,0,P(stats)});
        Word(source.Obj()+0x2d8)=P(stats);
        if (t.attached) {
            Word(p+0x1ec)=s+4;Word(p+0x1f0)=Word(s+4);Word(s+4)=p+0x1ec;
            Word(p+0x1e0)=P(&child);Word(p+0x1e4)=P(&child)+4;
        }
    }
    ~Original() {
        Call(0x40b880,{0,0,0,0,P(stats)});
        for (U e:{p,v,s}) Call(0x4fb400,{},{e});
    }
    void Play(const Trial& t) {
        blueprint32::Run(vm,t.call);
        U kills=Call(0x410220,{},{P(stats),P("KILLS"),0});
        U lost=Call(0x64f9a0,{},{P(home.stats.data),P(t.Lost().c_str()),0});
        U won=Call(0x64f9a0,{},{P((t.same?home:away).stats.data),P(t.Won().c_str()),0});
        std::printf("%d%d%d %d %d %d %s\n",Byte(v+0x185),Byte(p+0x185),Byte(p+0x186),
                    kills?Word(kills+0x24):0,lost?Word(lost+0x24):0,won?Word(won+0x24):0,
                    Result(vm).c_str());
    }
};
} // namespace killlua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    for (unsigned f:{0x5046e0,0x1066630,0x10783e0,0x1070280,0x1078a20,0xb661b0}) Call(f);
    // Keep the executable's base Entity kill. Observe the arguments where
    // Unit dispatch begins. The unitdeath test covers that handler itself.
    HookJump(0x79aa90,reinterpret_cast<void*>(killlua::Original::Kill));
    return killlua::Cases<killlua::Original>(argc,argv);
}

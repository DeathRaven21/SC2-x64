#pragma once
#include "script_task.h"
#include "unit_runtime.h"
#include "entity_catch.h"
#include "../materialize_fixture.h"

namespace materialize {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U lookup,active;
static U __thiscall Value(U p) { return p+4; }
static inline void __stdcall Done(U manager) { Check(manager==0x1234);Show(0xb0); }
static inline void __stdcall Assign(U base,U unit) { Check(unit==active);Show(base); }
static inline U __cdecl Initial() { return lookup; }
void String(U p,const char* name) {
    auto n=std::strlen(name);
    Check(n<16);
    std::memcpy(reinterpret_cast<void*>(p+4),name,n+1);
    Word(p+0x14)=n;Word(p+0x18)=15;
}

struct Rules {
    U* vt;
    U methods[51]{},category[8]{},mask=0,rogue[1]{};
    static U __thiscall Lookup(Rules* r,const char* name) {
        if (!std::strcmp(name,"ROGUENANITE")) { Show(0xc1);r->category[4]=P(r->rogue);r->category[5]=P(r->rogue)+4; }
        else {
            r->category[4]=P(&r->mask);r->category[5]=P(&r->mask)+4;
            Check(!std::strcmp(name,"COMMAND"));Show(0xc0);
        }
        return P(r->category);
    }
    Rules():vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&mask);category[5]=P(&mask)+4;
    }
};
struct Attack {
    U* vt;
    U methods[40]{};
    static void __thiscall Enable(Attack*,bool enabled) { Show(0xa0+enabled); }
    Attack():vt(methods) { methods[38]=P(reinterpret_cast<void*>(Enable)); }
};
struct Army {
    U* vt;
    U methods[22]{},brain[62]{},data[11]{};
    static U __thiscall GetStats(Army* a) { Show(0x91);return P(a->data); }
    static U __thiscall GetBrain(Army* a) { Show(0x92);return P(a->brain); }
    Army():vt(methods) {
        methods[7]=P(reinterpret_cast<void*>(GetBrain));
        methods[21]=P(reinterpret_cast<void*>(GetStats));
        Check(Call(0x80ae40,{},{P(data),0})==P(data));
    }
    ~Army() {
        Call(0x8119a0,{0,0,0,0,P(data)+0x20});Call(0x80af00,{P(data)+0x14});Call(0x80aed0,{0,0,0,0,P(data)});
    }
};
struct Original {
    script32::State vm;
    unit32::Unit builder,unit;
    Rules rules;
    Army army;
    Attack attack;
    U sim[0xb70/4]{},s=P(sim),u=unit.Obj(),e=unit.Entity();
    U bp[0x900/4]{0x135aef0},names[5][8]{};
    U vt[3]{0,0,P(reinterpret_cast<void*>(Value))},var[2]{P(vt)},values[1]{P(var)};
    explicit Original(const Sample& q) {
        active=u;
        Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
        Call(0x4fb060,{},{builder.Entity()});unit32::SetupEntity(builder.Entity(),true);
        Check(!vm.Run(script));
        if (q.n%9==4) Check(!vm.Run("actor.OnAwardExperience=false"));
        if (q.n%13==2) Check(!vm.Run("actor.OnStopBeingBuilt=nil"));
        scripttask32::Attach(vm,e,"actor");scripttask32::Attach(vm,builder.Entity(),"builder");
        Word(u+0x1ac)=s;Word(s+0x9fc)=P(values);Word(s+0xa00)=P(values)+4;
        Word(0x18dd01c+12)=0;var[1]=q.noDamage;
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        Check(!*reinterpret_cast<char*>(Call(0x75e720,{e})));
        Word(u+0x19c)=P(bp);
        String(P(bp)+8,"UaA0123");
        Check(!std::strcmp(reinterpret_cast<char*>(Call(0x75e720,{e})),"UaA0123"));
        Word(P(bp)+0x650)=Bits(q.cap?1.f:0.f);Word(P(bp)+0x5c)=9;
        if (q.n%3) String(P(bp)+0x698,"table");
        Word(P(bp)+0x520)=Bits(33.75f);Word(P(bp)+0x524)=Bits(12.75f);
        Word(s+0x8cc)=P(&rules);if (q.commander) rules.mask=1u<<9;
        Word(u+0x1b0)=P(&army);
        army.brain[0xd4/4]=q.strategic?0x1234:0;lookup=q.initial?0xb2:0;
        if (q.builder) { Word(u+0x774)=builder.Obj()+4;Word(builder.Obj()+4)=u+0x774; }
        if (q.base) Word(builder.Obj()+0x880)=0xb1;
        if (q.n%4) Word(u+0x848)=P(&attack);
        Byte(u+0x18c)=q.building;Word(u+0x154)=q.layer;
        Word(e+0x8c)=Bits(q.health);Word(e+0x90)=Bits(q.maxHealth);Word(e+0xd4)=Bits(q.progress);
        Word(u+0x318)=0x98760000;Word(u+0x31c)=0x123400ff;
        Word(u+0x310)=q.n%11?123:0x80000004;
        Byte(u+0x366)=q.n%7==3;Word(u+0x300)=q.blocked;
        if (q.abilities) Word(u+0x5bc)=56;
        Word(u+0x600)=P(names);Word(u+0x604)=P(names+5);
        for (U k=0;k<5;++k) { names[k][0]=k&1;String(P(names[k])+4,upgrades[k]); }
    }
    ~Original() {
        Call(0x4fb400,{},{e});Call(0x4fb400,{},{builder.Entity()});
    }
    void Upgrade(const char* name,bool state) {
        U x[7]{};String(P(x),name);
        Call(state?0x799730:0x7998a0,{0,0,0,0,0,u},{x[0],x[1],x[2],x[3],x[4],x[5],x[6]});
        for (auto& record:names) Show(record[0]);
    }
    void Award(int amount) {
        Call(0x79d0f0,{u},{U(amount)});Show(Word(u+0x310));
    }
    void Apply(float amount,int tick) {
        Word(s+0x920)=tick;
        Show(Bits(float(CallF(0x79d260,{0,e},{Bits(amount)}))));
        Show(Word(e+0xd4));Show(Word(e+0x8c));Show(Byte(u+0x18c)+2*Byte(u+0x18e));
        Show(Word(u+0x31c));Show(Word(u+0x818));
    }
    void Trace() {
        for (auto name:stats) {
            U p=Call(0x64f9a0,{},{P(army.data),P(name),0});
            Show(p?Word(p+0x24):0);
            Show(p && Word(p+0xb0)?Word(Word(Word(p+0xac))+16):0);
        }
        Check(!vm.Top());
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace materialize

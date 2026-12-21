#pragma once
#include "platoon.h"
#include "../skirmidle_fixture.h"

namespace skirmidle {
using namespace platoon32;
struct Manager {
    U pad[0x58/4]{};
    UnitSet units;
    U count=0;
    void Init(U brain,U item) {
        pad[0x18/4]=brain;
        pad[0x20/4]=item;pad[0x24/4]=item+4;
        pad[0x50/4]=15;
        Assign(P(this)+0x38,"Home");
    }
    void Add(U unit) {
        U result[2]{};
        Call(0x630920,{P(&units)},{P(result),unit});
        Check(result[1]&1);
    }
};
struct Node {
    Node *left=this,*parent=this,*right=this;
    stats32::Text key{};
    U value=0;
    unsigned char color=1,nil=1;
};
struct Original {
    static inline Original* current=nullptr;
    Trial trial;
    script32::State vm;
    World world;
    Brain self;
    U stage[5]{},armyVT[60]{},base[0xc4/4]{},strategy[0xfc/4]{},utility[0xb0/4]{};
    U rng[627]{},item[0x68/4]{},itemVT[5]{},pointer=P(item),settings[0x80/4]{},bpVT[6]{},bp[0x64/4]{};
    Manager engineers,factories;
    Node head,node;
    unit32::Unit units[N];
    static float __thiscall Cap(void*) { return current->trial.Full() ? 0.f:100.f; }
    static float __thiscall Used(void*) { return 0.f; }
    static U __thiscall AsEngineer(void*) { return 0; }
    static bool __thiscall Eligible(U* obj,U unit) {
        Check(obj==current->item);
        return current->trial.Eligible(Word(unit+0x198)-1);
    }
    static void __thiscall ApplyItem(U* obj,U unit,U brain) {
        Check(obj==current->item && brain==P(&current->self) && Word(unit+0x884)==P(obj));
        Value(70+Word(unit+0x198)-1);
        Value(obj[0x5c/4]);
    }

    explicit Original(Trial t,bool members=true) : trial(t) {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,Script);
        auto* army=world.army;
        auto* sim=world.sim.data;
        self.At(0x34)=P(army);self.At(0xcc)=P(sim);self.At(0xd4)=P(strategy);self.At(0xf0)=P(stage);
        Call(0x408d00,{P(stage)});
        Call(0x411510,{t.Seed(),0,P(rng)});
        std::memcpy(armyVT,reinterpret_cast<void*>(army[0]),sizeof armyVT);
        armyVT[0xa8/4]=P(reinterpret_cast<void*>(Cap));
        armyVT[0x58/4]=P(reinterpret_cast<void*>(Used));
        army[0]=P(armyVT);army[0x26c/4]=P(&self);
        sim[0x8dc/4]=P(vm.wrapper);
        sim[0x8f8/4]=P(utility);
        sim[0x920/4]=t.Tick();sim[0x924/4]=P(rng);
        Call(0x93e060,{},{P(utility)});
        utility[2]=P(sim);
        head.left=head.right=head.parent=&node;
        node.left=node.right=node.parent=&head;node.nil=0;
        node.key.capacity=15;node.key.size=4;std::memcpy(node.key.small,"Home",5);
        node.value=P(base);
        strategy[0x4c/4]=P(&self);
        strategy[0x58/4]=P(&head);strategy[0x5c/4]=1;
        base[0x34/4]=P(&self);base[0x38/4]=P(&factories);base[0x3c/4]=P(&engineers);
        itemVT[2]=P(reinterpret_cast<void*>(Eligible));
        itemVT[4]=P(reinterpret_cast<void*>(ApplyItem));
        item[0]=P(itemVT);item[1]=P(&self);item[0x48/4]=P(settings);item[0x5c/4]=20;
        bpVT[5]=P(reinterpret_cast<void*>(AsEngineer));
        settings[0]=P(bpVT);
        engineers.Init(P(&self),P(&pointer));factories.Init(P(&self),P(&pointer));
        bp[8]=15;Assign(P(bp)+8,"none");
        for (U j=0;j<N;++j) {
            U u=units[j].Obj();
            Word(u+0x198)=1+j;Word(u+0x19c)=P(bp);
            Word(u+0x1ac)=P(sim);Word(u+0x1b0)=P(army);
            if (!members) continue;
            Word(u+0x880)=P(base);Word(u+0x884)=P(item);
            (j<2 ? engineers:factories).Add(u);
        }
    }
    ~Original() {
        Call(0x93e2c0,{P(utility)});
        for (auto& u:units) Check(!Word(u.Obj()+4));
        self.At(0xf0)=0;self.At(0xd4)=0;
        Call(0x408d40,{},{P(stage)});
        current=nullptr;
    }
    void Queue(U j) {
        Value(Call(0x93e580,{},{P(utility),units[j].Obj()})&255);
    }
    void Idle(U j) { Call(0x91f130,{0,0,0,0,0,units[j].Obj()},{P(base)}); }
    void Stale(U mode) {
        U u=units[1].Obj();
        if (mode==1) Word(u+0x18c)=256;
        if (mode==2) Word(u+0x880)=0;
        if (mode==3) {
            U ptr=Word(u+4);
            Check(ptr && !Word(ptr+4));
            Word(ptr)=Word(u+4)=0;
        }
    }
    void Drain(U delta,bool active) {
        world.sim.data[0x920/4]=trial.Tick()+delta;
        utility[3]=active;
        Call(0x93e710,{},{P(utility)});
    }
    void CheckFactories(U mode) {
        world.sim.data[0x920/4]=trial.Tick()+7;
        U p=Word(units[2].Obj()+0x888);
        Check(p);
        if (!mode) Assign(p+0xa0,"ArmyPool");
        Word(Word(p+0x100)+0x40)=mode==1 ? 11:mode==2 ? 17:36;
        Word(p+0xf8)=mode==3 ? 0:P(item);
        U command[2]{},link[2]{trial.i%2 ? P(command+1):0,0},queue[7]{};
        queue[4]=P(link);queue[5]=P(link+2);
        Word(units[2].Obj()+0x75c)=P(queue);
        Call(0x91f280,{P(base)});
        Word(units[2].Obj()+0x75c)=0;
    }
    void Protect() {
        U p=Word(units[2].Obj()+0x888);
        Word(p+0x130)|=0x10000;
        Word(p+0xf8)=P(item);
        Word(units[2].Obj()+0x884)=P(item);
    }
    U Size() const { return (world.army[0x2c4/4]-P(world.list))/4; }
    void Dump() {
        Value(item[0x5c/4]);Value(rng[624]);Value(Size());
        Value(utility[0x50/4]);
        auto begin=utility[0x44/4],end=utility[0x48/4];
        Value((end-begin)/8);Value((utility[0x4c/4]-begin)/8);
        for (U i=begin;i<end;i+=8) Value(Word(i) ? Word(Word(i)-4+0x198):0);
        for (auto& u:units) {
            U p=Word(u.Obj()+0x888),squad=9;
            U found=Call(0x80eec0,{0,P(world.army)},{u.Obj(),P(&squad)});
            Check(found==p);
            Value(Word(u.Obj()+0x884)!=0);Value(squad);
            if (p) {
                Value(Word(Word(p+0x100)+0x40));Value(Word(p+0xf8)!=0);
                Value(Word(p+0xfc)==P(base));
            }
        }
    }
    void Finish() {
        for (auto& u:units) Call(0x80f1d0,{0,P(world.army)},{u.Obj()});
        while (Size()) {
            U p=world.list[0],old=Size();
            Assign(p+0xa0,"remove");
            Call(0x80f0a0,{0,P(world.army)},{P("remove")});
            Check(Size()+1==old);
        }
        Call(0x408ec0,{0,P(stage)});
        Check(!world.LinkCount());
    }
};
} // namespace skirmidle

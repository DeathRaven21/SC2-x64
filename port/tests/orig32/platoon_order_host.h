#pragma once
#include "platoon.h"
#include "ai_occupancy.h"
#include "command_queue.h"
#include "sim_unit_map.h"
#include "../platoon_order_fixture.h"
#include <algorithm>
#include <vector>

namespace porder {
using namespace platoon32;
inline void Prepare() {
    aibrain32::Setup();platoon32::Register();
    unit32::RegisterUnits(false);
    buildcheck::Prepare();
    for (unsigned f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,
                     0x107cc70,0x107cc90,0x107ccb0,0x107d410,0xb661b0}) Call(f);
}
inline void Finish() {
    Call(0x10b1060);Call(0x10b0fa0);
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
}

struct Original {
    using Category=category32::Category;
    static inline Original* current=nullptr;
    script32::State vm;
    World world;
    U brain[0xf8/4]{0x1362c30},stage[5]{};
    rules32::Rules rules{0x3c};
    Category carriers{},capture{},empty{};
    unitmap32::DB<N> entities;
    alignas(8) U raw[0xb70/4]{},commands[0xcd0/4]{};
    std::uint16_t terrain[17*17]{};
    U heights[3]{P(terrain),17,17},map[0x1578/4]{P(heights),0,0,0,16,16};
    U sim=P(raw),db=P(commands),army=P(world.army);
    buildcheck::Blueprint types[N];
    unit32::Unit units[N];
    cmdqueue32::Queue queues[N];
    Platoon platoon;
    U wakes=0;
    static void __thiscall Wake(void*) { ++current->wakes; }
    U dispatchVt[2]{0,P(reinterpret_cast<void*>(Wake))},dispatch=P(dispatchVt);
    static U __thiscall LookupSet(void*,const char* key) {
        if (!std::strcmp(key,"TRANSPORTATION")) return P(&current->carriers);
        if (!std::strcmp(key,"CAPTURE")) return P(&current->capture);
        return P(&current->empty);
    }
    explicit Original(Trial q) {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,"brain={} other={}");
        Call(0x408d00,{P(stage)});
        brain[0x34/4]=army;brain[0xcc/4]=sim;brain[0xf0/4]=P(stage);
        Word(army+8)=2;Word(army+0x268)=sim;Word(army+0x26c)=P(brain);
        std::memcpy(world.db,&entities,12);
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9cc)=P(world.db);Word(sim+0x9d0)=db;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Word(sim+0x8d0)=P(map);
        map[0x1534/4]=q.Water();map[0x1538/4]=Bits(q.Height());
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        rules.vt[50]=P(reinterpret_cast<void*>(LookupSet));
        for (auto* s:{&carriers,&capture,&empty}) s->Init();
        platoon.Init(world,"p","AI","pattern");
        platoon.At(0x34)=sim; Word(0x18ca52c)=sim;
        if (q.Joint()) platoon32::Assign(platoon.Obj()+0xbc,"Formation");
        for (int i=0;i<N;++i) {
            auto u=units[i].Obj();
            types[i].data[0]=0x135aef0;types[i].data[0x5c/4]=32+i;
            if (q.Carrier(i)) carriers.Add(32+i);
            Word(u+0x198)=1+i;Word(u+0x19c)=types[i].Obj();
            Word(u+0x1ac)=sim;Word(u+0x1b0)=army;
            Word(u+0x738)=q.Allows(i)?~0u:0;
            Word(u+0x18c)=q.Dead(i)?256:0;
            Word(u+0x758)=q.Mobile(i)?u:0;
            Word(u+0x75c)=P(queues+i);queues[i].unit=u;
            Word(u+0x84c)=Word(u+0x850)=P(&dispatch);
            entities.nodes[i].key=1+i;entities.nodes[i].value=units[i].Entity();
            if (i<q.Size()) Call(0x8421d0,{0,0,0,0,0,q.Squad(i)},{platoon.Obj(),u});
        }
    }
    ~Original() {
        std::vector<U> pending;
        for (auto& q:queues) {
            for (U j=0;j<q.values.Size();++j) {
                U command=q.values.At(j);
                if (std::find(pending.begin(),pending.end(),command)==pending.end()) pending.push_back(command);
            }
            Call(0x7fafc0,{},{P(&q)});
        }
        Check(pending.size()==Word(db+12));
        for (auto c:pending) Call(0x7f3070,{0,c},{1});
        Check(!Word(db+12));
        Call(0x7eb9a0,{},{db});
        for (auto* s:{&carriers,&capture,&empty}) s->Reset();
        Word(0x18ca52c)=0;
        current=nullptr;
        Call(0x408d40,{},{P(stage)});
    }
    void Move(Point& p,bool clear,bool transports,U kind,bool form) {
        cmdlist32::Vector result{};
        Check(Call(0x844210,{},{platoon.Obj(),P(&result),P(&p),clear,transports,kind,form})==P(&result));
        Value(result.Size());
        for (U i=0;i<result.Size();++i) Value(Word(result.At(i)+0x40));
        Call(0x65a090,{0,0,0,0,P(&result)});
    }
    void Report() {
        Value(wakes);Value(Word(db+12));
        for (auto& q:queues) {
            Value(q.values.Size());
            for (U j=0;j<q.values.Size();++j) {
                U c=q.values.At(j);
                for (U k=0x40;k<0x5c;k+=4) Value(Word(c+k));
                for (U k=0x98;k<0xb0;k+=4) Value(Word(c+k));
            }
        }
    }
};
} // namespace porder

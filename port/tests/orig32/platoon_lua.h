#pragma once
#include "platoon.h"
#include "../platoonlua_fixture.h"

namespace platoonlua32 {
using bvser32::Word;
using U=std::uint32_t;
inline void Prepare(std::initializer_list<U> forms) {
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    platoon32::Register();
    for (U fn:{0x107eb90,0x107ed80}) Call(fn);
    auto first=Word(0x152933c);
    for (U fn:forms) Call(fn);
    for (U p=Word(0x152933c);p!=first;p=Word(p+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(p+4)),
                    reinterpret_cast<const char*>(Word(p+8)),reinterpret_cast<const char*>(Word(p+12)));
}

template<unsigned N=8,unsigned M=3>
struct World {
    script32::State vm;
    platoon32::World world;
    aibrain32::Brain self;
    unit32::Unit units[N];
    platoon32::Platoon p[M];
    U side=P(world.army);

    explicit World(const char* extraInit="") {
        static_assert(M<=16);
        aibrain32::Apply(vm);
        Run(platoonlua::Init(N,M)+extraInit);
        self.Attach(vm,"brain");
        self.At(0x34)=side;
        self.At(0xcc)=P(&world.sim);
        Word(side+0x26c)=P(&self);
        Word(0x18ca52c)=Word(Word(vm.Get())+0x22c)=P(&world.sim);
        world.sim.data[0x8dc/4]=P(vm.wrapper);
        world.sim.data[0x938/4]=P(&side);
        world.sim.data[0x93c/4]=P(&side)+4;
        for (U j=0;j<N;++j) {
            U e=units[j].Entity();
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,true);
            scripttask32::Attach(vm,e,platoonlua::UnitName(j).c_str());
            Word(e+0x190)=0x400000+j;
        }
        for (U j=0;j<M;++j) {
            p[j].Init(world,j?platoonlua::GroupName(j).c_str():"ArmyPool","","");
            p[j].Attach(vm,platoonlua::GroupName(j).c_str());
        }
        U expired[13]{};
        Call(0x4fb060,{},{P(expired)});
        scripttask32::Attach(vm,P(expired),"expired");
        Call(0x4fb400,{},{P(expired)});
    }
    ~World() {
        Word(0x18ca52c)=Word(Word(vm.Get())+0x22c)=0;
        for (auto& u:units) Call(0x4fb400,{},{u.Entity()});
    }
    void Run(const std::string& text) { blueprint32::Run(vm,text); }
    std::string Result() { return aibrain32::Result(vm); }
};
} // namespace platoonlua32

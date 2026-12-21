#pragma once
#include "research_db.h"

namespace research32 {
inline void RegisterArchive() {
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (U f:{0xb5ec70,0xb5edb0,0x10985e0,0x10657f0,0x1065810,0x1065850,0x1065870,
              0x10658a0,0x10658e0,0x1065920,0x1065940,0x1065970,0x10659b0,0x1065c60,
              0x1065e00,0x1065e20,0x1065e60,0x1065e90,0x1065ed0,0x1066240,0x1066260,
              0x10662a0,0x10662b0,0x106b120,0x107d9f0,0x107fdd0,
              0x106c0e0,0x106c100,0x106c140,0x106c160,0x106c1a0,0x106c1e0,
              0x106c200,0x106c220,0x106c260,0x106c280}) Call(f);
    RegisterTypes();
    for (U f:{0x10814e0,0x1081520,0x10815f0,0x1081610,0x1081640,0x1081680}) Call(f);
}

struct Root {
    script32::State vm;
    alignas(8) U simData[0xb70/4]{0x1381b24};
    alignas(8) U armyData[0x268/4]{0x137c734};
    U sim=P(simData),army=P(armyData);
    Root() {
        Word(sim+0x8dc)=P(vm.wrapper);
        Call(0xb7f3f0,{sim+0x58});
    }
    template<class Archive> void Bind(Archive& a,bool reading,U target,U type) {
        U ref[]{target,type};
        if (reading) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
        else Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
    }
    template<class Archive> void Bind(Archive& a,bool reading) {
        Bind(a,reading,P(vm.wrapper),bvser32::Lookup(0x1530854));
        Bind(a,reading,sim,bvser32::Lookup(0x153feb4));
        Bind(a,reading,army,bvser32::Lookup(0x153fe98));
    }
    U NewDB() {
        U p=Call(0xefe00e,{},{0xcd0});
        Check(Call(0x8bc170,{},{p,sim})==p);
        return Word(sim+0x9d4)=p;
    }
    void Add(U db,U id,U c) {
        U value[]{id,c},result[2]{};
        Call(0x8bcba0,{db+4},{P(result),P(value)});
        Check(result[1]&255);
    }
    void Clear(U db) {
        while (Word(db+12)) {
            U cmd=Word(Word(Word(db+8))+16);
            Call(0x8b9f80,{},{cmd});
        }
        Call(0x8bda20,{},{db});
        Word(sim+0x9d4)=0;
    }
};
} // namespace research32

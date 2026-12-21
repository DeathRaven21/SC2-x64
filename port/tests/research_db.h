#pragma once
#include "../src/moho/ResearchDB.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/STISnapshot.h"
#include "blueprint_types.h"

namespace research64 {
using namespace Moho;
struct Army : SimArmy {
    Sim* sim=nullptr;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct World {
    Sim sim;
    Army armies[2];
    CResearchCmdDB db{&sim};
    explicit World(lua_State* L) {
        sim.mLua=L;
        sim.mResearchCommands=&db;
        for (unsigned j=0;j<2;++j) {
            armies[j].sim=&sim;
            armies[j].mConstant.mIndex=j;
            sim.mArmies.push_back(armies+j);
        }
    }
};
} // namespace research64

#pragma once
#include "ability_modifiers_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/AbilityModifiers.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "gpg/Archive.h"

namespace modifiers {
using namespace Moho;
struct Catalog final : ISpec {
    int ordinal=0;
    int NextBlueprintOrdinal() override { return ordinal++; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Army final : SimArmy, ICommandSpending {
    Sim sim;
    CAiBrain brain;
    CArmyStats stats;
    CEconomy economy;
    Unit* owner=nullptr;
    bool trace=true;
    Army() {
        sim.mArmies.push_back(this);
        economy.mSim=&sim;
        economy.mArmyIndex=0;
    }
    CArmyStats* GetStats() override { return &stats; }
    Sim* GetSim() const override { return const_cast<Sim*>(&sim); }
    CEconomy* GetEconomy() override { if (trace) Show(0xe0);return &economy; }
    CAiBrain* GetBrain() const override { Show(0xb0);return const_cast<CAiBrain*>(&brain); }
    void Record(Unit& unit,const SEconValue& values) override {
        Check(owner==&unit);
        Show(0xc0);
        for (int i=0;i<3;++i) Show(Bits(values[i]));
    }
};
} // namespace modifiers

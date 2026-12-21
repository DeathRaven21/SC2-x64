#pragma once
#include "skirmdemand_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/AiFactoryDemand.h"
#include "../src/moho/AiSkirmishResourceManager.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include <windows.h>

namespace demand {
using namespace Moho;
struct Army : SimArmy {
    Sim sim;
    Sim* GetSim() const override { return const_cast<Sim*>(&sim); }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native : RRuleGameRules {
    EntityDB db;
    Army army;
    RUnitBlueprint factory{"factory",this};
    std::unique_ptr<RUnitBlueprint> options[Count];
    RAbilityBlueprint converts[2]{{"convertenergy",this},{"convertenergyid",this}};
    Unit units[3];
    std::unique_ptr<AiSkirmishResourceManager> manager;
    mutable std::string trace;
    U excluded=0;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RBlueprint* AtOrdinal(int ordinal) const override {
        trace+=std::to_string(ordinal)+",";
        for (U j=0;j<Count;++j) if (U(ordinal)==Ordinals[j]) return options[j].get();
        std::abort();
    }
    RUnitBlueprint* FindUnit(const RResId& name) override {
        trace+=name.mName+",";
        for (auto& option:options) if (name.mName==option->mBlueprintId) return option.get();
        std::abort();
    }
    EntityCategory ParseCategory(const char* name) override {
        Check(!std::strcmp(name,"UPGRADEMODULE, ENGINEER"));
        return Set(excluded);
    }
    EntityCategory Set(U mask) {
        EntityCategory result;
        result.mHelper.mRules=this;
        for (U j=0;j<Count;++j) if (mask&(1u<<j)) result.mSet.Add(Ordinals[j]);
        return result;
    }
    explicit Native(Trial t) {
        auto& sim=army.sim;
        sim.mRules=this;sim.mEntities=&db;
        manager=std::make_unique<AiSkirmishResourceManager>(sim);
        army.mVariable.mCategories[1]=Set(t.Allowed());
        factory.mEconomy.mBuildable=Set(t.Buildable());
        excluded=t.Excluded();
        army.mVariable.mValues17C[0]=t.Boost();
        army.mVariable.mValues17C[1]=t.Factor();
        for (U j=0;j<Count;++j) {
            auto& bp=options[j];
            bp=std::make_unique<RUnitBlueprint>(Names[j],this);
            bp->mBlueprintOrdinal=Ordinals[j];
            bp->mEconomy.mBuildTime=t.Time(j);
            bp->mEconomy.mEnergyValue=t.Energy(j);
            bp->mEconomy.mMassValue=t.Mass(j);
        }
        for (U k=0;k<2;++k) {
            auto& b=converts[k];
            b.mResourceId.mName=b.mBlueprintId;
            b.mResource.mOnActivate.mTargetAmount=t.Conversion(k);
            b.mCooldown=t.Cooldown(k);
        }
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.mConstant.mEntity={Id(j)};
            unit.mConstant.mBlueprint=&factory;
            unit.mArmy=&army;
            auto& v=unit.GetAttributes().mValues;
            v[11]=t.ProductionE(j);v[12]=t.ProductionM(j);
            v[14]=t.Speed(j);v[21]=t.ScaleE(j);v[22]=t.ScaleM(j);
            auto& abilities=unit.mUnitVariable.mAbilities;
            abilities.resize(t.AbilityCount(j));
            for (U k=0;k<abilities.size();++k) abilities[k].mBlueprint=&converts[t.Ability(j,k)];
        }
    }
    static void Display(SEconValue value) { Value(Bits(value.mMass)); Value(Bits(value.mEnergy)); }
    void Estimate(Trial t) {
        Display(AiFactoryDemand(army,factory,t.ScaleM(2),t.ScaleE(2),t.Speed(2)));
    }
    void Show() {
        Display(manager->FactoryDemand()); Display(manager->Production());
    }
    void Add(U j) {
        manager->AddFactory(units[j]);
        manager->AddProducer(units[j]);
    }
    void Remove(U j) {
        manager->RemoveFactory(units[j]);
        manager->RemoveProducer(units[j]);
    }
};
} // namespace demand

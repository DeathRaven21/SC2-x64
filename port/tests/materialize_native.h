#pragma once
#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "materialize_fixture.h"
extern "C" {
#include <lua.h>
}

namespace materialize {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 9; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory command,rogue;
    const EntityCategory& LookupCategory(const char* name) const override {
        if (!std::strcmp(name,"ROGUENANITE")) { Show(0xc1);return rogue; }
        Check(!std::strcmp(name,"COMMAND"));Show(0xc0);
        return command;
    }
};
struct Base : AiSkirmishBase {
    unsigned trace;
    explicit Base(U v):trace(v) {}
    void UnitIdle(Unit&) override { std::abort(); }
    void UnitCompleted(Unit&) override { Show(trace); }
};
struct Manager : AiSkirmishStrategicManager {
    using AiSkirmishStrategicManager::AiSkirmishStrategicManager;
    void UnitCompleted(Unit&) override { Show(0xb0); }
};
struct Attack : IAiAttacker {
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    void SetAttackEnabled(bool enabled) override { Show(0xa0+enabled); }
};
struct Army : SimArmy {
    CAiBrain brain;
    CArmyStats data;
    Sim* GetSim() const override { return brain.mSim; }
    CAiBrain* GetBrain() const override { Show(0x92);return const_cast<CAiBrain*>(&brain); }
    CArmyStats* GetStats() override { Show(0x91);return &data; }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    Sim sim;
    Army army;
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    Manager manager{army.brain,sim,plan};
    Base origin{0xb1},initial{0xb2};
    Attack attack;
    Unit builder{&sim},unit{&sim};
    RUnitBlueprint bp{"UaA0123",&rules};
    void Attach(Unit& u,const char* name) {
        lua_getglobal(L,name);
        Check(u.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
    }
    explicit Native(const Sample& s) {
        SIM_RegisterVariables();
        dynamic_cast<TSimConVar<bool>&>(*CSimConCommand::Find("NoDamage")).Get(sim)=s.noDamage;
        CScriptObject::Register(L);Check(!vm.Run(script,"@materialize"));
        // The x86 runner checks the exception handler separately. On x64
        // a script failure must leave the same stack and state as no method.
        if (s.n%9==4) Check(!vm.Run("actor.OnAwardExperience=false","@off"));
        if (s.n%13==2) Check(!vm.Run("actor.OnStopBeingBuilt=function() missing() end","@error"));
        Attach(unit,"actor");Attach(builder,"builder");
        Check(!*unit.GetBlueprintId());
        unit.mConstant.mBlueprint=&bp;
        Check(!std::strcmp(unit.GetBlueprintId(),"UaA0123"));
        bp.mGeneral.mCapCost=s.cap?1.f:0.f;
        if (s.n%3) bp.mGeneral.mExperienceTable="table";
        bp.mEconomy.mEnergyValue=33.75f;bp.mEconomy.mMassValue=12.75f;
        sim.mRules=&rules;
        if (s.commander) rules.command.mSet.Add(9);
        unit.mArmy=&army;
        army.brain.mArmy=&army;army.brain.mSim=&sim;
        if (s.strategic) army.brain.mCommandSpending=&manager;
        if (s.initial) manager.mBases["INITIAL"]=&initial;
        if (s.builder) unit.mRelatedUnit.Set(&builder);
        if (s.base) builder.mSkirmishBase=&origin;
        if (s.n%4) unit.mAttacker=&attack;
        auto& e=unit.mVariable;
        e.mUnknown114=s.building;e.mLayer=ELayer(s.layer);
        e.mUnknown1C[0]=s.health;e.mUnknown1C[1]=s.maxHealth;
        e.mUnknown64=s.progress;
        auto& u=unit.mUnitVariable;
        u.mUnknown20=0x123400ff98760000ll;u.mUnknown18=s.n%11?123:0x80000004;
        u.mFlags68[6]=s.n%7==3;u.mUnknown04[1]=s.blocked;
        if (s.abilities) u.mAbilities.resize(1);
        u.mUpgrades.resize(5);
        for (int k=0;k<5;++k) u.mUpgrades[k]={bool(k&1),upgrades[k]};
    }
    ~Native() { army.brain.mCommandSpending=nullptr; }
    void Upgrade(const char* name,bool active) {
        unit.SetUpgrade(name,active);
        for (auto& u:unit.mUnitVariable.mUpgrades) Show(u.mUnknown00);
    }
    void Award(int amount) {
        unit.AwardExperience(amount);Show(unit.mUnitVariable.mUnknown18);
    }
    void Apply(float amount,int tick) {
        sim.mTick=tick;
        Show(Bits(unit.Materialize(amount)));
        auto& e=unit.mVariable;
        Show(Bits(e.mUnknown64));Show(Bits(e.mUnknown1C[0]));
        Show(e.mUnknown114+2*e.mUnknown116);
        Show(U(unit.mUnitVariable.mUnknown20>>32));
        Show(unit.mLastBuildTick);
    }
    void Trace() {
        for (auto name:stats) {
            auto* item=army.data.Find(name);
            Show(item?U(item->mValue.load()):0);
            Show(item && !item->mByBlueprint.empty()?Bits(item->mByBlueprint.at(&bp)):0);
        }
        Check(!lua_gettop(L));lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));lua_settop(L,0);
    }
};
} // namespace materialize

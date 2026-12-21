#pragma once
#include "../src/moho/BuildTaskHelper.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "buildprogress_fixture.h"
extern "C" {
#include <lua.h>
}

namespace buildprogress {
using namespace Moho;
struct Rules : RRuleGameRules {
    int serial=0;
    int NextBlueprintOrdinal() override { return serial++; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory data[categoryCount];
    const EntityCategory& LookupCategory(const char* key) const override {
        return data[Category(key)];
    }
};
struct Army : SimArmy {
    CEconomy economy{nullptr,0,{}};
    CArmyStats stats;
    Sim* GetSim() const override { return economy.mSim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return &stats; }
    CEconomy* GetEconomy() override { return &economy; }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    U n;
    Sim sim;
    Army army;
    Rules rules;
    CSimResources resources;
    CUnitCommand command;
    CUnitCommandQueue queue;
    RUnitBlueprint maker{"parent",&rules},bp{"UnitID",&rules};
    RUnitBlueprint eng{"eng",&rules},field{"field",&rules},reb{"reb",&rules};
    Unit builder{&sim},actor{&sim},guards[3];
    std::unique_ptr<CBuildTaskHelper> build;
    std::unique_ptr<CRepairTaskHelper> repair;
    void Attach(Unit& u,const char* name) {
        lua_getglobal(L,name);
        Check(u.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
    }
    explicit Native(const Sample& q):n(q.n) {
        SIM_RegisterVariables();
        CScriptObject::Register(L);Check(!vm.Run(script,"@buildprogress"));
        if (n%19==2) Check(!vm.Run("builder.OnStopBuild=function() missing() end","@error"));
        Attach(actor,"actor");Attach(builder,"builder");
        sim.mResources=&resources;sim.mRules=&rules;
        sim.mArmies.push_back(&army);army.economy.mSim=&sim;
        resources.Add(RESTYPE_Mass,{3,5,7,9});
        for (U j=0;j<categoryCount;++j)
            for (U k=0;k<5;++k) if (q.masks[j]&(1u<<k)) rules.data[j].mSet.Add(k);
        builder.mArmy=actor.mArmy=&army;
        builder.mConstant.mBlueprint=&maker;actor.mConstant.mBlueprint=&bp;
        maker.mBlueprintOrdinal=0;bp.mBlueprintOrdinal=1;
        if (q.related) actor.mRelatedUnit.Set(&builder);
        actor.mVariable.mLayer=builder.mVariable.mLayer=LAYER_Land;
        actor.mVariable.mUnknown1C[1]=101;
        actor.mVariable.mUnknown1C[0]=q.progress*101;
        actor.mVariable.mUnknown64=q.progress;
        actor.mVariable.mUnknown114=q.building;
        actor.mVariable.mUnknown115=n%13==4;
        actor.mUnitVariable.mUnknown20=1ll<<20;
        builder.mVariable.mUnknown115=n%17==3;
        builder.mUnitVariable.mUnknown20=n&8?65536:0;
        builder.mUnitVariable.mUpgrades.resize(1);
        builder.mUnitVariable.mUpgrades[0]={false,"unitid"};
        builder.mEconomy.mConsumptionFraction=q.fraction;
        builder.mCommandQueue=&queue;queue.mCommands.emplace_back(&command);
        command.mVariable.mUnknown68=55;command.mVariable.mUnknown6C=85;
        bp.mEconomy.mBuildTime=q.time;bp.mGeneral.mCapCost=0;
        maker.mBuild.mFinishBuildAnimDelay=q.delay;
        if (q.excluded) maker.mBuild.mExcludedBuildModifiers.mSet.Add(1);
        auto& values=builder.GetAttributes().mValues;
        values[0]=q.decay;values[14]=q.rate;values[16]=q.rateBonus;values[23]=q.scale;
        builder.mGuards.mMembers.resize(4,&builder);
        RUnitBlueprint* list[]={&eng,&field,&reb};
        for (U j=0;j<3;++j) {
            list[j]->mBlueprintOrdinal=j+2;
            guards[j].mSim=&sim;guards[j].mConstant.mBlueprint=list[j];
            guards[j].mUnitVariable.mUnknown20=(j==1 || (n&(4u<<j)))?32:0;
            builder.mGuards.mMembers[j+1]=&guards[j];
        }
    }
    ~Native() {
        queue.mCommands.clear();builder.mGuards.mMembers.ResetStorage();
    }
    void Assign(bool live) { builder.SetBuildTarget(live?&actor:nullptr); }
    void Power(float base,int exponent) { Show(Bits(BuildAssistPower(base,exponent))); }
    void Open(const Sample& s) {
        if (s.repair) repair=std::make_unique<CRepairTaskHelper>(builder);
        else {
            build=std::make_unique<CBuildTaskHelper>(builder,s.mode);
            build->mBonus=s.bonus;
            for (int i=0;i<4;++i) {
                bp.mPhysics.mBuildRestriction=ERuleBPUnitBuildRestriction(i);
                Show(build->Fits(bp,{3,5,7,9}));Show(build->Fits(bp,{1,2,4,7}));
            }
        }
    }
    void Start(bool go) {
        auto* t=go?&actor:nullptr;
        if (build) build->Start(t);
        else repair->Start(t,n%3==1?&builder:&actor);
    }
    bool Step(U tick) {
        builder.mUnitVariable.mFlags68[3]=!tick && (n&4);
        builder.mUnitVariable.mFlags68[5]=tick==1 && (n&8);
        return build ? build->Step():repair->Step();
    }
    void Stop(bool success) {
        if (build) build->Stop(success);
        else repair->Stop(success);
    }
    void Close() { build.reset();repair.reset(); }
    void State() {
        if (build) {
            Show(build->HasLiveTarget());Show(build->mActive);Show(Bits(build->mIncrement));
            Show(Bits(build->mPrevious));Show(Bits(build->mRelease));
        } else if (repair) {
            Show(bool(repair->mTarget.Get()));Show(repair->mActive);Show(Bits(repair->mIncrement));
        }
        Show(builder.mBuildTarget.Get()==&actor);Show(builder.mUnknown9B2);
        Show(Bits(builder.mUnitVariable.mUnknown2C[3]));
        Show(builder.mUnitVariable.mUpgrades[0].mUnknown00);
        Show(U(builder.mUnitVariable.mUnknown20));
        Show(U(actor.mUnitVariable.mUnknown20));Show(U(actor.mUnitVariable.mUnknown20>>32));
        Show(Bits(actor.mVariable.mUnknown64));Show(Bits(actor.mVariable.mUnknown1C[0]));
    }
    void Trace() {
        Show(Bits(army.economy.mTotals.mValues[0].mEnergy));
        Show(Bits(army.economy.mTotals.mValues[0].mMass));
        Check(!lua_gettop(L));lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));lua_settop(L,0);
    }
};
} // namespace buildprogress

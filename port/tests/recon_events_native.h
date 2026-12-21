#pragma once
#include "recon_events.h"
#include "reconcreate_native.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/InfluenceMap.h"

namespace reconevents {
using namespace Moho;
struct Rules final : RRuleGameRules {
    EntityCategory empty;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char*) const override { return empty; }
};
struct Events : Native {
    Rules rules;
    std::unique_ptr<CInfluenceMap> influence;
    Unit carrier;
    RAiSkirmishArchetypeBlueprint plan{"test",&rules};
    std::unique_ptr<AiSkirmishStrategicManager> strategy;
    AiSkirmishEvent sighting;
    ReconBlip* blip=nullptr;
    unsigned passes=0;
    explicit Events(Case c) : Native(c) {
        auto* L=vm.Get();
        Check(!vm.Run(callbacks,"@events"));
        sim.mRules=&rules;
        sim.mMap=&terrain;
        if (c.i&2) Check((sim.mLogFile=std::tmpfile())!=nullptr);
        auto& a=armies[0];
        a.mBrain=std::make_unique<CAiBrain>();
        a.mBrain->mArmy=&a;
        a.mBrain->mSim=&sim;
        if (c.i%4!=0) {
            strategy=std::make_unique<AiSkirmishStrategicManager>(*a.mBrain,sim,plan);
            a.mBrain->mCommandSpending=strategy.get();
            sighting.mCategory.mSet.Add(0);
            sighting.mSpec.mMinimum=1000;
            strategy->mEvents->mEvents[ESKIRMISHEVENT_EnemyUnitSighting].push_back(&sighting);
        }
        lua_getglobal(L,"brain");Check(a.mBrain->Attach(LuaObject(L,-1)));lua_settop(L,0);
        lua_getglobal(L,"source");Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_pop(L,1);
        if (c.i%13==0) Check(!vm.Run("brain.OnIntelChange=false","@mute"));
        // The x86 runner invokes the exception handler out of line. Here a
        // failing handler must leave later sensor callbacks unaffected.
        else if (c.i%17==0)
            Check(!vm.Run("local f=brain.OnIntelChange;brain.OnIntelChange=function(...) "
                          "f(...);error('intel callback') end","@error"));
        influence=std::make_unique<CInfluenceMap>(sim,a);
        a.mInfluenceMap=influence.get();
        recon[0]=CAiReconDBImpl(a,c.i%3==1);
        a.mRecon=recon;
        bp.mFootprint.mSizeX=1;
        bp.mFootprint.mSizeZ=2;
        bp.mGeneral.mCapCost=c.i%7 ? 1.f:0.f;
        if (c.i%5==0) a.mVariable.mSets[ALLIANCE_Ally].Add(1);
    }
    void Update(U prior,U flags,bool attached) {
        if (!blip) blip=Acquire(0,prior&8);
        auto& info=blip->mPerArmy[0];
        if (!passes++) info.mFlags=prior;
        unit.mParent.Set(attached ? &carrier:nullptr);
        recon[0].UpdateBlip(*blip,unit,flags);
        Print(info.mFlags);Print(info.mDead);Print(blip->mAttachedMobile);
        Print(U(influence->mLocations.size()));
    }
    void Clear() {
        recon[0].ClearBlip(*blip);
        Print(blip->mPerArmy[0].mFlags);Print(blip->mPerArmy[0].mVisible);
        Print(blip->mUnknown1A1);
    }
    void Results() {
        std::string trace;
        if (auto* file=sim.mLogFile) {
            std::rewind(file);
            while (true) {
                int c=std::fgetc(file);
                if (c==EOF) break;
                trace.push_back(char(c));
            }
            std::fclose(file);sim.mLogFile=nullptr;
        }
        Print(sighting.mCount);
        auto* L=vm.Get();
        Check(lua_gettop(L)==0);
        lua_getglobal(L,"result");
        Snapshot(&sim.mSync,lua_tostring(L,-1),trace);
        lua_pop(L,1);
    }
    ~Events() {
        spawn.reset();
        unit.mUnitMotion=nullptr;
        armies[0].mInfluenceMap=nullptr;
        armies[0].mRecon=nullptr;
        armies[0].mBrain->mCommandSpending=nullptr;
        strategy.reset();
        armies[0].mBrain.reset();
    }
};
} // namespace reconevents

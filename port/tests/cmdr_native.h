#pragma once
#include "platoon_order_host.h"
#include "cmdr_fixture.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/PlatoonCommander.h"
#include "../src/moho/PlatoonEngineer.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "gpg/Log.h"

namespace cmdr {
using namespace aibrain64;
struct Log final : gpg::LogTarget {
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
        std::puts(s.c_str());
    }
};
inline gpg::Vector3 Vec(Point p) { return {p.x,p.y,p.z}; }

struct Native : porder::Native {
    Scenario q;
    Unit& actor=units[0];
    CRandomStream rng;
    RAiSkirmishArchetypeBlueprint plan{"plan",&catalog};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    AiSkirmishBase base;
    RUnitBlueprint building{"energy",&catalog};
    AiConstructionUtility construction{sim};
    RAiSkirmishEngineerBlueprint spec;
    AiSkirmishItem item;
    explicit Native(Scenario s) : porder::Native(Trial{s.Empty()?13:11}),q(s),spec(s.JobName(),&catalog) {
        sim.mTick=3073;sim.mRandom=&rng;sim.mConstruction=&construction;
        rng.mTwister.Seed(q.Seed());
        game.self.mCommandSpending=&strategy;
        strategy.mStartupCount=3;
        base.mPosition=Vec(q.Base());base.mState->mBrain=&game.self;
        base.mState->mEngineers->mBrain=&game.self;
        if (q.HasJob()) base.mState->mEngineers->mItems.push_back(&item);
        construction.mTemplates["energy"]=&building;
        building.mEconomy.mEnergyValue=q.Cost(0);
        building.mEconomy.mMassValue=q.Cost(1);
        spec.mBuilderIds={q.Eligible()?q.Name():"other"};
        spec.mSkirmishResourceType=ESkirmishResourceType(q.Storage());
        spec.mUnitToBuild="energy";
        spec.mPlatoonBehavior=ESkirmishPlatoonTaskType(q.Behavior());
        spec.mStartupItem=q.Startup();
        spec.mAnnounceItem=q.Announce();
        spec.mInstanceCount=int(q.Limit());
        spec.mMaxInstanceCount=0;
        item.mBlueprint=&spec;item.mBrain=&game.self;item.mCount=1;item.mStarts=2;item.mPriority=4;
        types[0]->mBlueprintId=q.Name();
        actor.mSkirmishBase=q.HasBase()?&base:nullptr;
        actor.mVariable.mUnknown115=q.Dead();
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(q.Allow()?-1:0);
        for (auto r:{ECON_ENERGY,ECON_MASS}) {
            actor.GetAttributes().mValues[21+r]=q.Scale(r);
            strategy.mResources->AddType(spec.mSkirmishResourceType,r,.5f,-1.f);
            strategy.mResources->Credit(100,spec.mSkirmishResourceType,r);
        }
        platoon.mController=std::make_unique<RootPlatoonTask>(platoon);
    }
    ~Native() {
        game.self.mCommandSpending=nullptr;
        platoon.mController.reset();
    }
    void Pending(int step) {
        if (q.Busy()) actor.mSkirmishItem=step?nullptr:&item;
        if (step && q.Killed()) actor.mVariable.mUnknown115=true;
        if (step && q.Expired()) WEAK_InvalidateAll(actor.IUnit::mWeakHead);
        if (step && q.LoseBase()) actor.mSkirmishBase=nullptr;
        actor.mVariable.mTransform28.position=Vec(q.Spot(step));
    }
    void Trace() {
        Value(item.mCount);Value(item.mStarts);Value(strategy.mStartupCount);
        Value(item.mValid);Value(rng.mTwister.mIndex);
        Value(platoon.mSkirmishBase==&base);Value(platoon.mItem==&item);
        Value(actor.mSkirmishItem==&item);
        for (auto r:{ECON_ENERGY,ECON_MASS}) {
            Value(Bits(strategy.mResources->Reserved(actor,r)));
            Value(Bits(strategy.mResources->Available(spec.mSkirmishResourceType,r)));
        }
    }
    void Close() {
        platoon.mController.reset();
        strategy.mResources->Release(actor);
        Check(!actor.IUnit::mWeakHead);
    }
};
} // namespace cmdr

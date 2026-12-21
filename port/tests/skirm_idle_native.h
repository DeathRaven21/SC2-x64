#pragma once
#include "ai_brain_lua.h"
#include "skirmidle_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/PlatoonTask.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace skirmidle {
using namespace aibrain64;

struct Native : Host,AiSkirmishItemActions {
    Trial trial;
    EntityDB db;
    CTaskStage stage;
    Vm game{*this};
    Army& army=game.army;
    CRandomStream rng;
    AiSkirmishBase base;
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    RAiSkirmishFactoryBlueprint settings{"settings",&rules};
    AiSkirmishItem item;
    RUnitBlueprint bp{"none",&rules};
    Unit units[N];
    AiSkirmishGlobalUtility utility{sim};

    bool CanApply(Unit& u) override { return trial.Eligible(u.GetId().value-1); }
    void Apply(Unit& u,CAiBrain& brain) override {
        Check(&brain==&game.self && u.mSkirmishItem==&item);
        Value(70+u.GetId().value-1);
        Value(item.mCount);
    }
    explicit Native(Trial t,bool members=true) : trial(t) {
        game.Initialize(Script);
        sim.mEntities=&db;sim.mLua=game.L;sim.mSkirmish=&utility;
        sim.mTick=t.Tick();sim.mRandom=&rng;
        rng.mTwister.Seed(t.Seed());
        auto& brain=game.self;
        brain.mTaskStages[5]=&stage;brain.mCommandSpending=&strategy;
        army.SetUnitCap(t.Full() ? 0.f:100.f);
        strategy.mBases["Home"]=&base;
        auto& s=*base.mState;
        s.mBrain=s.mEngineers->mBrain=s.mFactories->mBrain=&brain;
        s.mEngineers->mBaseName=s.mFactories->mBaseName="Home";
        s.mEngineers->mItems=s.mFactories->mItems={&item};
        item.mBlueprint=&settings;item.mCount=20;item.mBrain=&brain;item.mActions=this;
        for (U j=0;j<N;++j) {
            auto& u=units[j];
            u.mConstant.mEntity.value=1+j;u.mConstant.mBlueprint=&bp;
            u.mSim=&sim;u.mArmy=&army;
            if (!members) continue;
            u.mSkirmishBase=&base;u.mSkirmishItem=&item;
            (j<2 ? s.mEngineers->mUnits:s.mFactories->mUnits).Insert(&u);
        }
    }
    ~Native() {
        utility.mPending.clear();
        for (auto& unit:units) Check(!unit.IUnit::mWeakHead);
        game.self.mTaskStages[5]=nullptr;
        game.self.mCommandSpending=nullptr;
    }
    void Queue(U j) { Value(utility.Schedule(units[j])); }
    void Idle(U j) { base.UnitIdle(units[j]); }
    void Stale(U mode) {
        auto& u=units[1];
        if (mode==1) u.mVariable.mUnknown115=true;
        if (mode==2) u.mSkirmishBase=nullptr;
        if (mode==3) WEAK_InvalidateAll(u.IUnit::mWeakHead);
    }
    void Drain(U delta,bool active) {
        sim.mTick=trial.Tick()+delta;
        utility.mActive=active;
        utility.ProcessIdleUnit();
    }
    void CheckFactories(U mode) {
        sim.mTick=trial.Tick()+7;
        auto* p=units[2].mPlatoon;
        Check(p!=nullptr);
        if (!mode) p->mUniqueName="ArmyPool";
        p->mController->mType=ESkirmishPlatoonTaskType(mode==1 ? 11:mode==2 ? 17:36);
        p->mItem=mode==3 ? nullptr:&item;
        CUnitCommand command;
        CUnitCommandQueue queue(&units[2]);
        queue.mCommands.emplace_back(trial.i%2 ? &command:nullptr);
        units[2].mCommandQueue=&queue;
        base.CheckFactories();
        units[2].mCommandQueue=nullptr;
        queue.mCommands.clear();
    }
    void Protect() {
        auto* p=units[2].mPlatoon;
        p->mFlag132=true;
        p->mItem=&item;
        units[2].mSkirmishItem=&item;
    }
    void Dump() {
        Value(item.mCount);Value(rng.mTwister.mIndex);Value(U(army.mPlatoons.size()));
        Value(utility.mLastTick);
        Value(U(utility.mPending.size()));Value(U(utility.mPending.capacity()));
        for (auto& p:utility.mPending) Value(p.Get() ? p.Get()->GetId().value:0);
        for (auto& u:units) {
            auto* p=u.mPlatoon;
            auto squad=ESquadClass(9);
            Check(army.FindPlatoon(u,squad)==p);
            Value(u.mSkirmishItem!=nullptr);Value(U(squad));
            if (p) {
                Value(p->mController->mType);Value(p->mItem!=nullptr);
                Value(p->mSkirmishBase==&base);
            }
        }
    }
    void Finish() {
        for (auto& u:units) army.RemoveFromPlatoon(u);
        while (!army.mPlatoons.empty()) {
            auto old=army.mPlatoons.size();
            army.mPlatoons.front()->mUniqueName="remove";
            army.Disband("remove");
            Check(army.mPlatoons.size()+1==old);
        }
        stage.Tick();
        Check(db.mEntitySets.mNext==&db.mEntitySets);
    }
};
} // namespace skirmidle

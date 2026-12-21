#pragma once
#include "ai_brain_lua.h"
#include "platoon_order_fixture.h"
#include "../src/moho/PlatoonOrders.h"
#include "../src/moho/PlatoonTask.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"
#include <windows.h>

namespace porder {
using namespace aibrain64;
struct Rules : Catalog {
    EntityCategory carriers,capture,empty;
    const EntityCategory& LookupCategory(const char* name) const override {
        if (std::strcmp(name,"TRANSPORTATION")==0) return carriers;
        if (std::strcmp(name,"CAPTURE")==0) return capture;
        return empty;
    }
};
struct Native : Host,IAiCommandDispatch {
    Rules catalog;
    Vm game{*this};
    EntityDB entities;
    CCommandDB db{&sim};
    STIMap terrain{16,16};
    std::unique_ptr<RUnitBlueprint> types[N];
    Unit units[N];
    std::unique_ptr<CUnitMotion> motion[N];
    CUnitCommandQueue queues[N];
    CTaskStage stage;
    CPlatoon platoon;
    U wakes=0;
    void Wake() override { ++wakes; }
    explicit Native(Trial q) {
        game.Initialize("brain={} other={}");
        sim.mRules=&catalog;
        sim.mLua=game.L;
        sim.mEntities=&entities;
        sim.mCommandManager=&db;
        terrain.SetWater(q.Water(),q.Height());
        sim.mMap=&terrain;
        game.army.mConstant.mIndex=2;
        game.self.mTaskStages[5]=&stage;
        platoon.mArmy=&game.army;platoon.mSim=&sim;
        if (q.Joint()) platoon.mTextBC="Formation";
        for (int i=0;i<N;++i) {
            types[i]=std::make_unique<RUnitBlueprint>("actor",&catalog);
            types[i]->mBlueprintOrdinal=32+i;
            if (q.Carrier(i)) catalog.carriers.mSet.Add(32+i);
            auto& u=units[i];
            u.mConstant.mEntity.value=i+1;
            u.mConstant.mBlueprint=types[i].get();
            u.mArmy=&game.army;u.mSim=&sim;
            u.mVariable.mUnknown115=q.Dead(i);
            u.mDispatch=u.mAlternateDispatch=this;
            if (q.Mobile(i)) {
                motion[i]=std::make_unique<CUnitMotion>(u);
                u.mUnitMotion=motion[i].get();
            }
            u.mCommandQueue=queues+i;queues[i].mUnit=&u;
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(q.Allows(i)?-1:0);
            Check(entities.Index(u));
            if (i<q.Size()) platoon.Assign(u,ESquadClass(q.Squad(i)));
        }
    }
    ~Native() {
        platoon.mController.reset();
        for (auto& q:queues) q.Clear();
        while (!db.mCommands.empty()) delete db.mCommands.begin()->second;
        for (auto& u:units) {
            entities.Unindex(u);u.mUnitMotion=nullptr;
        }
    }
    void Move(Point& p,bool clear,bool carriers,U kind,bool form) {
        gpg::Vector3 goal{p.x,p.y,p.z};
        auto result=MovePlatoon(platoon,goal,clear,carriers,ESquadClass(kind),form);
        Value(result.size());
        for (auto& link:result) Value(link.Get()->mConstant.mId);
        p.y=goal.y;
    }
    void Report() {
        Value(wakes);Value(db.mCommands.size());
        for (auto& q:queues) {
            Value(q.mCommands.size());
            for (auto& link:q.mCommands) {
                auto& c=link.Get()->mConstant;
                auto& v=link.Get()->mVariable;
                Value(c.mId);Value(c.mFormationId);
                for (auto f:{c.mOrientation.w,c.mOrientation.x,c.mOrientation.y,c.mOrientation.z,c.mScale})
                    Value(Bits(f));
                Value(v.mType);Value(v.mTarget.mType);Value(v.mTarget.mEntity.value);
                for (auto f:{v.mTarget.mPosition.x,v.mTarget.mPosition.y,v.mTarget.mPosition.z})
                    Value(Bits(f));
            }
        }
    }
};
} // namespace porder

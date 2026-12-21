#pragma once
#include "navcontrol_fixture.h"
#include "build_occupancy.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace navcontrol {
using namespace Moho;
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct NativeEngine {
    occupancy::Spatial terrain;
    Sim sim;
    Army army;
    Rules rules;
    RUnitBlueprint bp{"unit",&rules};
    NativeEngine() {
        sim.mMap=&terrain.map;
        Check(terrain.map.SetPlayableArea({2,1,13,11}));
    }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native : Listener<EAiNavigatorEvent> {
    Unit unit;
    Entity target;
    Agent a;
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    CUnitCommand command;
    CUnitCommandQueue queue{&unit};
    CUnitMotion motion{unit};
    NavigationGoal area;
    CAiNavigatorAir air;
    CAiNavigatorLand land;
    CAiNavigatorImpl& nav;
    Native(NativeEngine& e,const Frame& t)
        : nav(t.air?static_cast<CAiNavigatorImpl&>(air):static_cast<CAiNavigatorImpl&>(land)) {
        e.terrain.Begin(t);
        e.sim.mTick=int(t.tick);
        e.army.mVariable.mUnknown10C=t.unrestricted;
        e.bp.mFootprint=e.terrain.main;e.bp.mAltFootprint=e.terrain.alternate;
        e.bp.mAir.mCanFly=t.flying;e.bp.mAir.mStartTurnDistance=t.radius;
        e.bp.mPhysics.mMaxAcceleration=t.acceleration;
        if (t.queued) queue.mCommands.emplace_back(&command);
        unit.mCommandQueue=&queue;
        unit.mSim=&e.sim;unit.mArmy=&e.army;unit.mConstant.mBlueprint=&e.bp;
        unit.mVariable.mTransform28.position=t.old;
        unit.mVariable.mLayer=ELayer(t.layer);unit.mVariable.mUnknown117=t.alt;
        unit.mUnitVariable.mUnknown20=t.tag;unit.mUnknown9AF=t.flying;
        unit.mUnitMotion=&motion;unit.mNavigationAgent=&a;
        motion.mTargetLayer=LAYER_Water;motion.mDirection={1,-2,3};
        motion.mVelocity={.4f,.3f,.1f};motion.mLastIdleTick=-11;
        target.mVariable.mTransform28.position=t.old;
        a.mUnknown28=t.state;a.mFlags=t.through;a.mUnknown6C=.5f;
        a.mGoalCell={3,7};a.mPosition=t.old;
        a.mSteering.mGoal={t.point.x,t.point.z};
        a.mSteering.mMaxSpeed=6;a.mSteering.mTurnRate=2;
        if (t.group) a.mGroup=group;
        group->mPlacementFlags=t.placement;group->mFlags=t.groupFlags;
        nav.mUnit=&unit;nav.mStatus=EAiNavigatorStatus(t.status);nav.mGoal=t.point;
        nav.mTracked.Set(&target);
        air.mRequested=t.mu?t.old:t.point;air.mUnknown84=true;
        land.mGoalCell={3,std::int16_t(t.different?6:7)};
        nav.Subscribe(*this);
        area.area=t.area;
    }
    void OnEvent(EAiNavigatorEvent event) override {
        Log(0x100+event);Log(nav.GetStatus());Log(nav.mTracked.Get()!=nullptr);
    }
    void Snapshot() {
        auto goal=nav.CurrentGoal();
        Raw(&goal,3);Raw(&nav.mGoal,3);
        Log(nav.ReachedGoal());Log(nav.IsSteering());Log(nav.GetStatus());
        Log(nav.mTracked.Get()==&target);Log(a.mUnknown28);Log(a.mFlags);
        Raw(&a.mUnknown6C,1);Raw(&a.mGoalCell,1);Raw(&a.mSteering.mGoal,2);
        Raw(&motion.mDestination,3);Raw(&motion.mDirection,3);
        Log(motion.mTargetLayer);Log(motion.mUnknown8C);Log(motion.mLastIdleTick);
        Log(U(unit.mUnitVariable.mUnknown20));Log(group->mFlags);
        if (&nav==&air) {Raw(&air.mRequested,3);Log(air.mUnknown84);}
    }
};
} // namespace navcontrol

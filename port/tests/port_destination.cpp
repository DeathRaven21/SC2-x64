#include "destination_fixture.h"
#include "../src/moho/NavigationAgent.h"
#include "build_occupancy.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitBlueprint.h"

namespace destination {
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
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    occupancy::Spatial terrain;
    Sim sim;
    Army army;
    Rules rules;
    RUnitBlueprint bp{"unit",&rules};
    Native() { sim.mMap=&terrain.map;Check(terrain.map.SetPlayableArea({2,1,13,11})); }
    void Test(const Trial& t) {
        terrain.Begin(t);
        sim.mTick=int(t.tick);
        army.mVariable.mUnknown10C=t.unrestricted;
        bp.mAir.mCanFly=t.flying;
        bp.mAir.mStartTurnDistance=t.radius;
        Unit unit;
        CUnitCommand cmd;
        CUnitCommandQueue queue{&unit};
        if (t.queued) queue.mCommands.emplace_back(&cmd);
        unit.mCommandQueue=&queue;
        unit.mSim=&sim;unit.mArmy=&army;unit.mConstant.mBlueprint=&bp;
        unit.mVariable.mTransform28.position=t.old;
        unit.mVariable.mLayer=ELayer(t.layer);
        unit.mUnitVariable.mUnknown20=t.tag;
        CUnitMotion m{unit};unit.mUnitMotion=&m;
        m.mTargetLayer=LAYER_Water;m.mDirection={1,-2,3};m.mUnknown8C=true;
        m.mLastIdleTick=-17;m.mSurface=-35;
        if (t.warp) m.Warp({{1,0,0,0},t.point});
        else {
            if (t.shortcut) m.SetDestination(t.point,{},LAYER_None);
            else m.SetDestination(t.point,t.direction,ELayer(t.requested));
            m.UpdateSurface(t.point);
        }
        Raw(&m.mDestination,3);Raw(&m.mDirection,3);Raw(&m.mSurface,1);
        Raw(&m.mTargetLayer,1);Raw(&m.mLastIdleTick,1);Raw(&unit.mUnitVariable.mUnknown20,1);
        std::printf("%d%d%d,",m.mUnknown8C,m.mUnknown90,!unit.mDirty.Empty());
        if (t.warp) { Raw(&unit.mVariable.mTransform28,7);Raw(&unit.mVariable.mTransform44,7); }
        Agent agent;
        unit.mNavigationAgent=&agent;
        m.FacePosition(t.point);
        Raw(&agent.mHeading,1);Raw(&agent.mFacingX,1);Raw(&agent.mFacingZ,1);
        unit.mUnknown9AF=t.flying;
        m.HoldPosition(t.unrestricted ? &t.point:nullptr);
        Raw(&m.mDestination,3);Raw(&m.mTargetLayer,1);
        std::printf("%d,",m.mUnknown8C);
        unit.mNavigationAgent=nullptr;
        unit.mUnitMotion=nullptr;unit.mCommandQueue=nullptr;
    }
};
} // namespace destination
int main(int argc,char** argv) { return destination::Run<destination::Native>(argc,argv); }

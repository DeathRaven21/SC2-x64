#include "../src/moho/UnitNavigation.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/SimArmy.h"
#include "unitnav_fixture.h"

namespace unitnav {
using namespace Moho;
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
static SOCellPos Unpack(U p) { return {std::int16_t(p),std::int16_t(p>>16)}; }
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { std::abort(); }
    CArmyStats* GetStats() override { std::abort(); }
};
struct Native {
    Sim sim;
    Spec spec;
    RUnitBlueprint bp{"unitnav",&spec};
    Unit unit{&sim};
    Agent agent;
    PathGrid grids[13]{};
    PathGrids manager;
    STIMap map{16,16};
    explicit Native(const Input& d) {
        for(auto& grid:grids) grid={Input::width,Input::height,{},d.cells};
        grids[12].width=0;
        for(U i=0;i<d.grids;++i) {
            manager.regions.push_back(grids+i);
            manager.costs.push_back(grids+6+i);
        }
        sim.mPathGrids=&manager;
        sim.mWaterChecks=d.water;
        sim.mMap=&map;map.SetWater(d.wet,1.f);
        unit.mConstant.mBlueprint=&bp;
        bp.mFootprint.mSizeX=d.footprint;
        bp.mAltFootprint.mSizeX=d.alt;
        bp.mNavigation.mRadius=d.radius;
        bp.mNavigation.mCostFieldCategory=ERuleBPUnitCostFieldSize(d.category);
        bp.mNavigation.mFootprintSizeX=d.sizeX;
        unit.mVariable.mUnknown117=d.alternate;
        unit.mNavigationAgent=d.agent?&agent:nullptr;
        unit.mUnitVariable.mPathMove=EPathMoveType(d.start);
        agent.mTag=6;
        agent.mCell=Unpack(d.from);
        agent.mPreviousCell=Unpack(d.to);
        agent.mPosition={2.25f,13.f,6.75f};
        agent.mFlagsA0=d.start&1;
        if (d.kind) {
            agent.mCosts=grids+(d.kind==1?12:6);
            agent.mRegions=grids+(d.kind==1?12:0);
        }
    }
    void Map(const Input& d) {
        EPathMoveType type=PMT_Invalid;
        Show(PathMoveForUnit(sim,type,d.size,ERuleBPUnitMovementType(d.movement)));Show(type);
        type=PMT_Land_Large_Water_Floor;
        Show(PreferLandPath(sim,type,Unpack(d.from),Unpack(d.to)));Show(type);
    }
    U Key(const PathGrid* p) { return p?U(1+p-grids):0; }
    void Spawn(const Input& d,const Placement& p) {
        NavigationManager world;
        Army army;
        CUnitMotion motion(unit);
        // Post-load registration also enters here with nonzero archived
        // velocities. The new agent starts with its own planner state.
        motion.mVelocity={p.velocity[0],p.velocity[1],p.velocity[2]};
        motion.mPreviousVelocity={p.velocity[3],p.velocity[4],p.velocity[5]};
        sim.mGroupPlanner=&world;
        army.mConstant.mIndex=p.army;
        unit.mArmy=&army;
        unit.mVariable.mLayer=ELayer(p.layer);
        auto& v=p.pose;
        unit.mVariable.mTransform28={{v[0],v[1],v[2],v[3]},{v[4],v[5],v[6]}};
        unit.mUnitMotion=d.agent?&motion:nullptr;
        unit.mNavigationAgent=nullptr;
        unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(d.movement);
        unit.mUnknown9AF=p.flying;
        auto& physics=bp.mPhysics;
        physics.mMaxSpeed=p.speed;physics.mTurnRate=p.turn;
        physics.mMaxAcceleration=p.accel;physics.mMaxBrake=p.brake;
        physics.mCollisionPushClass=int(p.priority);physics.mCollisionPushable=p.pushable;
        physics.mCollisionSoftResolve=p.soft;physics.mRotateOnSpot=p.rotate;
        bp.mAir.mMaxAirspeed=p.airSpeed;bp.mAir.mTurnSpeed=p.airTurn;
        bp.mNavigation.mRepulseRange=p.range;bp.mNavigation.mMaxRepulseForce=p.force;
        bp.mNavigation.mGroundFriction=p.friction;bp.mNavigation.mIgnoreNeighbors=p.ignore;
        // A loaded unit can still own its motion after combat cleanup
        // removed its old navigation agent.
        unit.mVariable.mUnknown115=p.killed;
        unit.mUnknown1A1=p.killed;
        bp.mNavigation.mDisableOnKilled=p.disableOnKilled;
        RegisterUnitNavigation(unit);
        Show(world.AgentOrder().size());
        if (unit.mNavigationAgent) {
            auto& a=*unit.mNavigationAgent;
            auto& s=a.mSteering;
            for (auto velocity:{motion.mVelocity,motion.mPreviousVelocity})
                for (float x:{velocity.x,velocity.y,velocity.z}) Show(Bits(x));
            Show(a.mAgentId);Show(unit.mUnitVariable.mPathMove);Show(a.mTag);
            Show(Key(a.mCosts));Show(Key(a.mRegions));
            for (float x:{a.mPosition.x,a.mPosition.z,a.mPosition.y,a.mDirection.x,a.mDirection.z,
                          a.mCurrentHeading,a.mHeading,s.mSpeed,a.mUnknownA4}) Show(Bits(x));
            for (float x:{a.mDisplacement.x,a.mDisplacement.z,s.mVelocity.x,s.mVelocity.z}) Show(Bits(x));
            Show(Pack(a.mCell.x,a.mCell.z));Show(Pack(a.mPreviousCell.x,a.mPreviousCell.z));
            Show(s.mFlags21&1);Show(s.mFlags4D&1);Show(s.mFlags80&1);Show(a.mFlagsA0&7);
            Show(a.mIndexMask);Show(a.mFlagsD8&1);Show(a.mIndexLevel);Show(a.mBucketId);
            for (float x:{a.mRadius,s.mUnknown08,s.mUnknown0C,s.mMaxSpeed,s.mAccel,s.mBrake,
                          s.mUnknown1C,s.mUnknown20,s.mTurnRate,s.mUnknown2C,a.mPadding}) Show(Bits(x));
            Show(a.mPriority);Show(a.mUnknown05&3);Show(s.mTurnFirst);
        }
        unit.mNavigationAgent=nullptr;unit.mUnitMotion=nullptr;unit.mArmy=nullptr;sim.mGroupPlanner=nullptr;
    }
    void Change(U movement) {
        ChangeMovement(unit,ERuleBPUnitMovementType(movement));
        Show(unit.mUnitVariable.mMovement);Show(unit.mUnitVariable.mPathMove);Show(agent.mTag);
        Show(Key(agent.mCosts));Show(Key(agent.mRegions));
        Show(Key(AgentCosts(agent)));Show(Key(AgentRegions(agent)));
        Show(Pack(agent.mCell.x,agent.mCell.z));
        Show(Pack(agent.mPreviousCell.x,agent.mPreviousCell.z));Show(agent.mPositionFlags);
        Show(Bits(agent.mPosition.x));Show(Bits(agent.mPosition.z));Show(Bits(agent.mPosition.y));
    }
};
} // namespace unitnav
int main(int argc,char** argv) { return unitnav::Run<unitnav::Native>(argc,argv); }

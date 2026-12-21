#include "UnitNavigation.h"
#include "CommandGroups.h"
#include "NavigationAgent.h"
#include "NavigationManager.h"
#include "UnitTerrain.h"
#include "../gpg/FloatMath.h"
#include "PathSearch.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>

namespace Moho {
namespace {
// The field tested at grid +4 is width * height (0xb54cb0).
const PathGrid* NonEmpty(const PathGrid* grid) {
    return grid && grid->width && grid->height ? grid : nullptr;
}

int CostFieldSize(const Unit& unit,const RUnitBlueprint& bp) {
    const auto& nav=bp.mNavigation;
    switch (nav.mCostFieldCategory) {
    case RULEUCF_UseRadius: break;
    case RULEUCF_Small: return 0;
    case RULEUCF_Medium: return 1;
    default: return 2;
    }
    float radius=nav.mRadius;
    if (!(radius>=0.f)) {
        auto size=nav.mFootprintSizeX;
        if (!size) size=unit.GetFootprint()->mSizeX;
        radius=size*.5f;
    }
    return radius<=1.5f ? 0 : radius<=2.5f ? 1 : 2;
}
} // namespace

const PathGrid* AgentCosts(const NavigationAgent& agent) { return NonEmpty(agent.mCosts); }
const PathGrid* AgentRegions(const NavigationAgent& agent) { return NonEmpty(agent.mRegions); }

void SetAgentCosts(NavigationAgent& agent,const PathGrid* grid) {
    // PathGrids owns the backing storage. Even assignment of the same
    // grid can move an agent whose current cell lies outside the interior.
    agent.mCosts=grid;
    if (!grid || grid->width<3 || grid->height<3 || InPathInterior(*grid,agent.mCell)) return;
    auto p=agent.mCell=ClampPathCell(*grid,agent.mCell);
    agent.SetPosition({float(p.x),agent.mPosition.y,float(p.z)},true);
}

void SetAgentRegions(NavigationAgent& agent,const PathGrid* grid) {
    agent.mRegions=grid;
}

bool PathMoveForUnit(const Sim& sim,EPathMoveType& type,int size,ERuleBPUnitMovementType movement) {
    if (size>=0 && size<=2) type=EPathMoveType(size);
    int last=sim.mPathGrids ? int(sim.mPathGrids->costs.size())-1 : -1;
    switch (movement) {
    case RULEUMT_Land: return true;
    case RULEUMT_Air: type=PMT_Air; return true;
    case RULEUMT_Water:
    case RULEUMT_SurfacingSub:
        type=EPathMoveType(std::min(0,last));
        return true;
    case RULEUMT_Amphibious:
        if (sim.mWaterChecks) type=PMT_Land_Large_Water_Floor;
        type=EPathMoveType(std::min(int(type),last));
        return true;
    case RULEUMT_Hover:
    case RULEUMT_Jump:
    case RULEUMT_AmphibiousFloating:
        if (sim.mWaterChecks) type=PMT_Land_Medium_Water_Surface;
        return true;
    case RULEUMT_Special:
        type=PMT_Land_Small_Water_Surface;
        return false;
    default: return false;
    }
}

bool PreferLandPath(const Sim& sim,EPathMoveType& type,SOCellPos from,SOCellPos to) {
    if (!sim.mWaterChecks || type!=PMT_Land_Large_Water_Floor ||
        PathWater(sim,to.x,to.z) || PathWater(sim,from.x,from.z) || !sim.mPathGrids)
        return false;
    auto* grid=sim.mPathGrids->Regions(PMT_Land_Large_Water_Abyss);
    if (!grid || !SamePathRegion(*grid,from,to)) return false;
    type=PMT_Land_Large_Water_Abyss;
    return true;
}

void UnregisterUnitNavigation(Unit& unit) {
    if (unit.mNavigationAgent) NavigationPlanner::Unregister(*unit.mNavigationAgent);
}

void RegisterUnitNavigation(Unit& unit) {
    if (!unit.HasUnitMotion()) return;
    auto* manager=dynamic_cast<NavigationManager*>(unit.mSim?unit.mSim->mGroupPlanner:nullptr);
    if (!manager) throw std::logic_error("unit navigation requires a navigation manager");
    const auto& bp=*unit.GetUnitBlueprint();
    const auto& nav=bp.mNavigation;
    const auto& physics=bp.mPhysics;
    const auto& pose=unit.GetTransform();
    const auto [w,x,y,z]=pose.rotation;
    SCoordsVec2 facing{(z*x+w*y)*2.f,1.f-(y*y+x*x)*2.f};
    auto& a=manager->CreateAgent({pose.position.x,pose.position.z},facing,&unit);
    unit.mNavigationAgent=&a;
    unsigned width=nav.mFootprintSizeX?nav.mFootprintSizeX:unit.GetFootprint()->mSizeX;
    a.mRadius=nav.mRadius>=0?nav.mRadius:float(width)*.5f;
    auto& s=a.mSteering;
    s.mUnknown08=unit.mUnknown9AF?bp.mAir.mMaxAirspeed:physics.mMaxSpeed;
    s.mMaxSpeed=s.mUnknown0C*s.mUnknown08;
    s.mUnknown1C=unit.mUnknown9AF?bp.mAir.mTurnSpeed:physics.mTurnRate*.01745329238474369f;
    s.mTurnRate=s.mUnknown20*s.mUnknown1C;
    a.mPriority=std::uint8_t(physics.mCollisionPushClass);
    a.mUnknown05=std::uint8_t(physics.mCollisionPushable)|(std::uint8_t(physics.mCollisionSoftResolve)<<1);
    s.mTurnFirst=physics.mRotateOnSpot;
    s.mAccel=gpg::LoadX87(physics.mMaxAcceleration);
    s.mBrake=gpg::LoadX87(physics.mMaxBrake);
    a.mPadding=nav.mRepulseRange>=0?nav.mRepulseRange:1.5f;
    s.mUnknown2C=nav.mMaxRepulseForce>=0?nav.mMaxRepulseForce:3.f;
    a.mFlagsD8=nav.mIgnoreNeighbors?0:1;
    a.mUnknownA4=gpg::LoadX87(nav.mGroundFriction);
    a.mIndexMask=1u<<(unit.ArmyIndex()&31);
    RefreshNavigationLayer(unit);
    ChangeMovement(unit,unit.mUnitVariable.mMovement);
    if (unit.mUnknown9AF) {
        a.mFlagsD8&=~1u;
        s.mFlags21|=1;
        s.mSpeed=0;
        s.mFlags4D|=1;
        a.mFlagsA0|=3;
        s.mFlags80|=1;
    }
}

void ChangeMovement(Unit& unit,ERuleBPUnitMovementType movement) {
    auto& data=unit.mUnitVariable;
    data.mMovement=movement;
    auto* agent=unit.mNavigationAgent;
    if (!agent || (AgentCosts(*agent) && movement==RULEUMT_Jump)) return;
    data.mPathMove=PMT_Invalid;
    auto* bp=unit.GetUnitBlueprint();
    if (!bp || !unit.mSim) return;
    EPathMoveType type=PMT_Invalid;
    if (!PathMoveForUnit(*unit.mSim,type,CostFieldSize(unit,*bp),movement)) return;
    data.mPathMove=type;
    agent->mTag=std::uint8_t(type);
    auto* grids=unit.mSim->mPathGrids;
    SetAgentCosts(*agent,grids ? grids->Costs(type) : nullptr);
    SetAgentRegions(*agent,grids ? grids->Regions(type) : nullptr);
}
} // namespace Moho

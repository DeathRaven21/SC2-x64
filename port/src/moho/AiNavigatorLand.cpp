#include "AiNavigator.h"
#include "CommandGroups.h"
#include "CommandQueue.h"
#include "NavigationGoal.h"
#include "NavigationGroupRoute.h"
#include "NavigationRoute.h"
#include "NavigationSteer.h"
#include "PathSearch.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitNavigation.h"
#include "UnitTerrain.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
bool Same(SOCellPos a,SOCellPos b) { return a.x==b.x && a.z==b.z; }
void SampleGoalHeight(const Unit& u,gpg::Vector3& p) {                         // 0x660150
    p.y=float(u.mSim->mMap->LayerHeight(p.x,p.z,u.GetFootprint()->mOccupancyCaps));
}

bool FindRoute(NavigationAgent& agent,NavigationGroup* group,Sim& sim,SCoordsVec2 goal,bool force) {
    EPathMoveType type;
    if (group) {
        if ((group->mFlags&1) && !(agent.mMotionFlags&1)) {
            if (auto route=group->mState.mRoute.lock(); route && ApplyRoute(agent,route)) return true;
        }
        type=EPathMoveType(group->mType);
    } else {
        type=EPathMoveType(agent.mTag);
        PreferLandPath(sim,type,agent.mCell,TruncatedCell({goal.x,0,goal.z}));
    }
    if (!force && TryReuseRoute(agent,type,goal)) return true;
    if (!sim.mGroupPlanner) throw std::logic_error("land navigator requires a route manager");
    auto route=sim.mGroupPlanner->RequestRoute(type,agent.mCell,goal,15.f);
    return route && ApplyRoute(agent,route);
}
} // namespace

bool CAiNavigatorLand::PrepareGoal(SCoordsVec2& goal,bool force,bool& changed) const {
    auto& agent=*mUnit->mNavigationAgent;
    auto cell=TruncatedCell({goal.x,0,goal.z});
    changed=false;
    if (!force && Same(cell,agent.mGoalCell) && agent.mUnknown28<=5) return true;
    changed=true;
    auto& data=mUnit->mUnitVariable;
    if (data.mMovement==RULEUMT_Jump) {
        auto adjusted=cell;
        if (!AdjustPathCell(*mUnit->mSim,data.mPathMove,adjusted,254,20)) return false;
        if (!Same(cell,adjusted)) {
            cell=adjusted;
            goal={float(cell.x),float(cell.z)};
        }
    }
    if (mUnit->mArmy && mUnit->mArmy->IsHuman()) {
        auto command=CurrentCommandType(*mUnit);
        if (command==UNITCOMMAND_Move || command==UNITCOMMAND_FormMove) {
            auto start=agent.mCell;
            if (auto* regions=AgentRegions(agent))
                return SamePathRegion(*regions,start,cell);
        }
    }
    return true;
}

bool CAiNavigatorLand::RequestGoal(SCoordsVec2 goal,bool force) {
    auto& agent=*mUnit->mNavigationAgent;
    auto group=agent.mGroup.lock();
    if (agent.mBucketId==0xffff) RefreshNavigationLayer(*mUnit);
    bool changed;
    if (!PrepareGoal(goal,force,changed)) {
        AbortMove(true);
        return false;
    }
    if (mUnit->mUnitVariable.mMovement==RULEUMT_Jump) {
        agent.mFlagsA0|=1;
        SetSteeringGoal(agent,goal);
        mStatus=AINAVSTATUS_Steering;
    } else {
        if (changed && !FindRoute(agent,group.get(),*mUnit->mSim,goal,force)) {
            AbortMove(true);
            return false;
        }
        mStatus=AINAVSTATUS_Thinking;
    }
    mMovement=mUnit->mUnitVariable.mMovement;
    mGoalCell=agent.mGoalCell;
    mGoal.x=gpg::LoadX87(agent.mSteering.mGoal.x);
    mGoal.z=gpg::LoadX87(agent.mSteering.mGoal.z);
    SampleGoalHeight(*mUnit,mGoal);
    if (group && !(group->mFlags&1)) ActivateGroupRoute(*group);
    return true;
}

bool CAiNavigatorLand::SetGoal(const NavigationGoal& goal,bool force) {
    auto p=goal.PointFor(*mUnit);
    return RequestGoal({p.x,p.y},force);
}
bool CAiNavigatorLand::SetGoalXYZ(const gpg::Vector3& p,bool force) {
    return RequestGoal({p.x,p.z},force);
}
bool CAiNavigatorLand::SetGoalXZ(const Vector2f& p,bool force) {
    return RequestGoal({p.x,p.y},force);
}
bool CAiNavigatorLand::UpdateGoal(const gpg::Vector3& p) {
    auto* agent=mUnit->mNavigationAgent;
    if (agent && !Same(mGoalCell,{-1,-1})) {
        if (auto group=agent->mGroup.lock(); group && Same(group->mState.mGoalCell,mGoalCell)) {
            ClearGroupRoute(*group);
            ResetGroupRoute(*group);
        }
        mGoalCell={-1,-1};
    }
    return SetGoalXYZ(p,false);
}
void CAiNavigatorLand::Track(Entity* entity) {
    if (entity) SetGoalXYZ(entity->mVariable.mTransform28.position,false);
    mTracked.Set(entity);
}

int CAiNavigatorLand::Tick() {
    if (mUnit->mSim) SIM_Log(*mUnit->mSim,"0x%08x's nav tick.\n",mUnit->GetId().value);
    auto* a=mUnit->mNavigationAgent;
    if (!a) {
        AbortMove(true);
        return 1;
    }
    if (mStatus!=AINAVSTATUS_Thinking && mStatus!=AINAVSTATUS_Steering) return 1;
    if (mMovement!=RULEUMT_None && mMovement!=mUnit->mUnitVariable.mMovement)
        RequestGoal(a->mSteering.mGoal,true);
    if (mStatus==AINAVSTATUS_Thinking) {
        // The original selects its handle before attempting a group fallback.
        // When the slot was empty, readiness is checked on the next tick.
        auto route=a->FirstRoute();
        if (auto group=a->mGroup.lock()) {
            if (!route) {
                if (auto fallback=group->mState.mRoute.lock()) ApplyRoute(*a,fallback);
            }
            if (Same(group->mState.mGoalCell,{-1,-1})) return 1;
        }
        if (a->mUnknown28>1 && a->mUnknown28!=4) mStatus=AINAVSTATUS_Steering;
        else if (route && route->State().mDirections) {
            if (!CanUseRoute(*route,RouteStart(*route,a->mAgentId))) {
                AbortMove(true);
                return 1;
            }
            mStatus=AINAVSTATUS_Steering;
        }
    }
    CheckArrival();
    return 1;
}
} // namespace Moho

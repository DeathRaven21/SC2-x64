#include "NavigationSteer.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "RotationMath.h"
#include "../gpg/FloatMath.h"
#include <cmath>

namespace Moho {
namespace {
SCoordsVec2 Forward(float heading) {
    auto a=gpg::LoadX87(heading);
    return {float(draw::Sine(a)),float(draw::Cosine(a))};
}
bool CanFinish(const NavigationAgent& a,const NavigationGroup* group) {
    return !group || (a.mMotionFlags&1) || (group->mPlacementFlags&1) ||
           (a.mSteering.mFlags21&1);
}
} // namespace

bool DetachRouteStart(NavigationRoute& route,std::uint32_t id) {
    return route.State().mStarts.erase(id)!=0;
}

void ClearNavigationRoutes(NavigationAgent& agent) {
    for (int i=1;i>=0;--i) {
        auto& route=agent.mRoutes[i];
        if (route) {
            DetachRouteStart(*route,agent.mAgentId);
            route.reset();
        }
    }
}

void SetSteeringGoal(NavigationAgent& agent,SCoordsVec2 p) {
    auto& state=agent.mSteering;
    ClearNavigationRoutes(agent);
    state.mFlags4D|=1;
    agent.mUnknownDC=1;
    state.mUnknown55=0;
    agent.mFacingX=gpg::LoadX87(agent.mDirection.x);
    agent.mFacingZ=gpg::LoadX87(agent.mDirection.z);
    agent.mUnknown56=16;
    state.mGoal={gpg::LoadX87(p.x),gpg::LoadX87(p.z)};
    agent.mGoalCell=TruncatedCell({p.x,0,p.z});
    auto cell=agent.mCell;
    const float dx=float(cell.x-agent.mGoalCell.x),dz=float(cell.z-agent.mGoalCell.z);
    state.mDistanceSquared=dz*dz+dx*dx;
    float distance=state.mTurnRate>0 ? state.mMaxSpeed/state.mTurnRate : 0;
    float stop=state.mBrake>0 ? (state.mMaxSpeed*state.mMaxSpeed/state.mBrake)*.5f : 0;
    if (stop>distance) distance=stop;
    if (state.mMaxSpeed>distance) distance=state.mMaxSpeed;
    agent.mUnknown50=distance>10.f ? 10.f : distance;
    agent.mUnknown28=1;
    if (state.mTurnFirst && state.mSpeed==0 && !(agent.mFlags&1) && !(state.mFlags21&1)) {
        agent.mHeading=float(draw::Atan2(p.x-agent.mPosition.x,p.z-agent.mPosition.z));
        if (agent.mCurrentHeading!=agent.mHeading) agent.mUnknown28=0;
    }
    // 0x7bbf60 tests a linear sample. An attachment can leave the agent
    // beyond the cost buffer, where no blocked cell has been sampled.
    if (auto* grid=agent.mCosts;
        grid && !(state.mFlags21&1) && !(agent.mFlagsA0&1) && grid->LinearAt(cell)>=254 &&
        PathSearch(*grid).Adjust(cell,{-1,-1},254,20))
        agent.SetPosition({float(cell.x),agent.mPosition.y,float(cell.z)},true); // 0xb35940
}

void StopNavigationAgent(NavigationAgent& agent,bool success,bool abort) {
    auto& state=agent.mSteering;
    agent.mUnknownDC=0;
    state.mUnknownE8={};
    auto group=agent.mGroup.lock();
    if (abort) agent.mUnknown28=7;
    else if (!success) agent.mUnknown28=6;
    else if (agent.mFlags&1) agent.mUnknown28=4;
    else if (group && !(agent.mMotionFlags&1) && !(state.mFlags21&1)) agent.mUnknown28=2;
    else agent.mUnknown28=5;
    state.mFlags80&=~1u;
    ClearNavigationRoutes(agent);
    if (!(agent.mFlags&1)) {
        state.mVelocity={};
        if (state.mBrake==0) state.mSpeed=0;
    }
    bool grouped=agent.mUnknown28==2;
    agent.mHeading=grouped ? group->mState.mHeading : agent.mCurrentHeading;
    auto direction=Forward(agent.mHeading);
    if (!grouped) agent.mDirection=direction;
    agent.mFacingX=direction.x;
    agent.mFacingZ=direction.z;
}

void FinishNavigationAgent(NavigationAgent& agent) {
    if (CanFinish(agent,agent.mGroup.lock().get())) StopNavigationAgent(agent,true,false);
}

void CheckGoalDistance(NavigationAgent& agent) {
    auto& state=agent.mSteering;
    if (agent.mFlags&1) {
        float radius=state.mMaxSpeed/state.mTurnRate;
        if (radius>agent.mUnknown6C) agent.mUnknown6C=radius;
    }
    auto goal=state.mGoal;
    auto group=agent.mGroup.lock();
    if (group && !(agent.mMotionFlags&1) && (group->mFlags&1)) {
        if (group->mLeader && (group->mLeader->mFlags&1)) return;
        if (!(group->mPlacementFlags&1)) return;
        auto& slots=group->mState.mSlots;
        if (state.mGroupIndex<slots.size() && (slots[state.mGroupIndex].mFlags35&1))
            goal=slots[state.mGroupIndex].mGoal;
    }
    float dx=agent.mPosition.x-goal.x,dz=agent.mPosition.z-goal.z;
    if (agent.mUnknown6C*agent.mUnknown6C>=dx*dx+dz*dz && CanFinish(agent,group.get()))
        StopNavigationAgent(agent,true,false);
}

bool LimitSteeringSpeed(SCoordsVec2& v,float maximum) {
    float r2=v.x*v.x+v.z*v.z;
    if (!(r2>maximum*maximum)) return false;
    float scale=maximum/std::sqrt(r2);
    v.x*=scale;
    v.z*=scale;
    return true;
}
} // namespace Moho

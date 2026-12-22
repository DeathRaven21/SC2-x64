#include "NavigationGroupRoute.h"
#include "PathSearch.h"
#include "RotationMath.h"
#include "../gpg/FloatMath.h"
#include <algorithm>

namespace Moho {
namespace {
bool Equal(SOCellPos a,SOCellPos b) { return a.x==b.x && a.z==b.z; }
float AngleDelta(float angle) {
    constexpr float pi=3.14159274f;
    if (angle>pi) return angle-2*pi;
    return angle< -pi ? angle+2*pi : angle;
}
} // namespace

void SetGroupSlots(NavigationGroup& group,bool active) {                       // 0xb3d4b0
    auto& state=group.mState;
    for (auto index:state.mOrder) {
        auto& slot=state.mSlots[index];
        slot.mFlags35=(slot.mFlags35&~1u)|unsigned(active);
        slot.mUnknown34=0;
        slot.mUnknown2C=1;
    }
    state.mUnknown76=active ? std::uint16_t(group.mAgentCount) : 0;
}

void ClearGroupRoute(NavigationGroup& group) {
    group.mLeader=nullptr;
    group.mState.mCosts=nullptr;
    group.mState.mRoute.reset();
}

bool SetGroupRoute(NavigationGroup& group,std::shared_ptr<NavigationRoute> route) {
    auto& state=group.mState;
    auto* leader=group.mLeader;
    state.mRoute=route;
    SOCellPos goal{};
    if (route) {
        state.mCosts=route->State().mActiveCosts;
        goal=route->State().mGoalCell;
    } else if (leader) {
        auto* costs=leader->mCosts;
        state.mCosts=(leader->mSteering.mFlags21&1) || !costs || !costs->width || !costs->height
            ? nullptr : costs;
        goal=leader->mGoalCell;
    } else state.mCosts=nullptr;
    bool arrived=!Equal(group.mLeaderCell,{-1,-1}) && Equal(group.mLeaderCell,goal);
    group.mPlacementFlags=(group.mPlacementFlags&~1u)|unsigned(arrived);
    state.mGoalCell=goal;
    if (!state.mCosts) SetGroupSlots(group,true);
    if (leader) {
        auto& s=leader->mSteering;
        float radius=std::min(s.mMaxSpeed/std::max(s.mTurnRate,4.f),10.f)+.01f;
        if (leader->mUnknown6C>radius) radius=leader->mUnknown6C;
        if (radius<1.5f) radius=1.5f;
        if ((leader->mFlags&1) && radius<5.f) radius*=2.f;
        state.mUnknown40=radius*radius;
    }

    SCoordsVec2 delta{float(goal.x)-group.mLeaderPosition.x,float(goal.z)-group.mLeaderPosition.z};
    state.mUnknown48=delta.x*delta.x+delta.z*delta.z;
    float heading=float(draw::Atan2(delta.x,delta.z));
    float direction=heading;
    if (route && route->State().mDirections && Equal(goal,route->State().mRequested)) {
        auto& grid=*route->State().mDirections;
        group.mLeaderCell=ClampToPathGrid(grid,group.mLeaderCell);
        auto bits=grid.At(group.mLeaderCell);
        if (!(bits&0x80)) {
            auto dir=PathDirection(bits);
            NormalizePathDirection(delta);
            if (dir.z*delta.z+dir.x*delta.x<=0)
                direction=float(draw::Atan2(dir.x,dir.z));
        }
    }
    if (!(group.mFlags&4)) {
        float change=AngleDelta(state.mHeading-heading);
        if (change>=1.04719758f || change<=-1.04719758f) group.mFlags|=4;
    }
    group.mHeading=state.mHeading=direction;
    return true;
}

void ResetGroupRoute(NavigationGroup& group) {
    auto& state=group.mState;
    group.mPlacementFlags&=~3u;
    state.mFlags60&=~2u;
    state.mUnknown4D=1;
    state.mLimit=21;
    state.mUnknown6C=0;
    state.mSlotMin=state.mSlotMax={};
    state.mUnknown75=1;
    state.mUnknown78=0;
    auto* leader=group.mLeader;
    if (!leader) {
        ClearGroupRoute(group);
        group.mFlags|=2;
        state.mGoalCell=group.mLeaderCell={-1,-1};
        return;
    }
    group.mLeaderPosition={gpg::LoadX87(leader->mPosition.x),gpg::LoadX87(leader->mPosition.z)};
    group.mLeaderCell=leader->mCell;
    state.mPreviousCell=leader->mPreviousCell;
    group.mFlags&=~2u;
    SetGroupRoute(group,leader->ActiveRoute());
    unsigned cost=state.mCosts ? state.mCosts->LinearAt(group.mLeaderCell):0;
    state.mLimit=std::uint8_t(std::min(cost+20,254u));
}

void ActivateGroupRoute(NavigationGroup& group) {
    if (group.mFlags&1) return;
    for (auto index:group.mState.mOrder) {
        auto* agent=group.mState.mSlots[index].mAgent;
        agent->mMotionFlags&=~1u;
    }
    ClearGroupRoute(group);
    ResetGroupRoute(group);
    group.mFlags|=1;
}

void ActivateGroupRoute(NavigationGroup& group,std::shared_ptr<NavigationRoute> route) {
    ActivateGroupRoute(group);
    if (route && route!=group.mState.mRoute.lock())
        SetGroupRoute(group,std::move(route));
}
} // namespace Moho

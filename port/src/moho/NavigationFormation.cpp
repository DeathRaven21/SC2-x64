#include "NavigationFormation.h"
#include "NavigationGroupRoute.h"
#include "NavigationSteer.h"
#include "NavigationSpeedCounts.h"
#include "NavigationLayout.h"
#include "NavigationGoal.h"
#include "NavigationRouteCost.h"
#include "PathSearch.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
bool Moving(const NavigationAgent& a) {
    return a.mUnknown28<=1 || a.mUnknown28==4;
}

SOCellPos Goal(const NavigationGroupState& s) {
    if (s.mGoalCell.x==-1 && s.mGoalCell.z==-1 && !s.mOrder.empty())
        return s.mSlots[s.mOrder.front()].mAgent->mGoalCell;
    return s.mGoalCell;
}

bool Participates(const NavigationAgent& a,SOCellPos goal) {
    return (a.mGoalCell.x==goal.x && a.mGoalCell.z==goal.z) ||
           (a.mSteering.mFlags4D&1) || a.mBucketId==0xffff;
}

using Speeds=detail::NavigationSpeedCounts;
void ApplySpeed(NavigationGroup& group,const Speeds& speeds) {
    // The executable walks an ordered tree. A tie retains the lower speed.
    unsigned most=0;
    for (auto [speed,count]:speeds.values) {
        if (count<=most) continue;
        most=count;
        group.mForwardDistance=speed;
    }
    group.mFlags&=~16u;
}
} // namespace

void StopFormation(NavigationGroup& group,bool success) {
    group.mPlacementFlags=(group.mPlacementFlags&~2u)|(unsigned(success)<<1);
    auto& s=group.mState;
    for (unsigned i:s.mOrder) {
        auto& a=*s.mSlots[i].mAgent;
        if (!(a.mMotionFlags&1)) StopNavigationAgent(a,success,false);
    }
}

void DeactivateFormation(NavigationGroup& group) {
    group.mFlags&=~1u;
    StopFormation(group,(group.mPlacementFlags&2)!=0);
}

bool FormationMoving(const NavigationGroup& group) {
    auto& s=group.mState;
    for (unsigned i:s.mOrder)
        if (Moving(*s.mSlots[i].mAgent)) return true;
    return false;
}

void ReleaseFormationMembers(NavigationGroup& group) {
    auto& s=group.mState;
    for (unsigned i:s.mOrder) s.mSlots[i].mAgent->mMotionFlags|=1;
}

unsigned FormationSlot(const NavigationGroup& group,const NavigationAgent* agent) {
    if (!agent) return 0;
    auto& s=group.mState;
    for (unsigned i:s.mOrder)
        if (s.mSlots[i].mAgent==agent) return i;
    return 0;
}

bool CheckFormationArrival(NavigationGroup& group) {
    auto& s=group.mState;
    bool wait=true;
    if (!--s.mUnknown4D) {
        s.mUnknown4D=10;
        SetGroupSlots(group,false);
        wait=false;
    }
    if (group.mPlacementFlags&2) return wait;
    auto* leader=group.mLeader;
    bool passThrough=leader && (leader->mFlags&1);
    if (passThrough) {
        float reach=leader->mUnknown6C*leader->mUnknown6C;
        if (reach>s.mUnknown40) s.mUnknown40=reach;
        bool arrived=false;
        for (unsigned i:s.mOrder) {
            auto& slot=s.mSlots[i];
            auto& a=*slot.mAgent;
            if (a.mUnknown28<4) {
                float dx=slot.mGoal.x-a.mPosition.x,dz=slot.mGoal.z-a.mPosition.z;
                slot.mDistanceSquared=dx*dx+dz*dz;
                if (!(s.mUnknown40>=slot.mDistanceSquared)) continue;
            }
            arrived=true;
            break;
        }
        if (!arrived) return wait;
    } else if (FormationMoving(group)) return wait;

    group.mPlacementFlags|=2;
    s.mRoute.reset();
    group.mFlags&=~1u;
    if (passThrough) StopFormation(group,true);
    return false;
}

void UpdateFormationSpeed(NavigationGroup& group) {
    auto& s=group.mState;
    SOCellPos goal=Goal(s);
    Speeds speeds;
    for (unsigned i:s.mOrder) {
        auto& a=*s.mSlots[i].mAgent;
        if (Participates(a,goal)) speeds.Count(a.mSteering.mMaxSpeed);
    }
    ApplySpeed(group,speeds);
}

namespace {
float Squared(SOCellPos a,SOCellPos b) {
    float dx=float(a.x-b.x),dz=float(a.z-b.z);
    return dx*dx+dz*dz;
}

SOCellPos Center(const NavigationGroupState& s) {
    if (!s.mUnknown09 || s.mOrder.empty()) return {};
    SCoordsVec2 position{};
    for (unsigned i:s.mOrder) {
        auto& a=*s.mSlots[i].mAgent;
        position.x+=a.mPosition.x;
        position.z+=a.mPosition.z;
    }
    float scale=1.f/float(s.mOrder.size());
    return TruncatedCell({position.x*scale,0,position.z*scale});
}
} // namespace

bool SelectFormationLeader(NavigationGroup& group) {
    auto& s=group.mState;
    if (s.mOrder.empty()) return true;
    if (group.mLeader) {
        if (group.mFlags&16) UpdateFormationSpeed(group);
        if ((group.mPlacementFlags&1) || Moving(*group.mLeader)) return false;
        if (!FormationMoving(group)) {
            group.mFlags&=~1u;
            return true;
        }
    }
    if (group.mFlags&8) BuildFormationRows(group);
    Speeds speeds;
    bool moving=false;
    NavigationAgent* candidate=nullptr;
    if (!(group.mPlacementFlags&1)) {
        auto goal=Goal(s);
        auto center=Center(s);
        unsigned bestCost=std::numeric_limits<unsigned>::max();
        float bestDistance=std::numeric_limits<float>::max();
        float minX=0,maxX=0;
        for (unsigned i:s.mOrder) {
            auto& slot=s.mSlots[i];
            auto& a=*slot.mAgent;
            if (!Participates(a,goal)) continue;
            maxX=std::max(maxX,slot.mUnknown14.x);
            minX=std::min(minX,slot.mUnknown14.x);
            speeds.Count(a.mSteering.mMaxSpeed);
            if (!Moving(a)) continue;
            moving=true;
            if (a.mFlagsA8&1) continue;
            auto route=a.ActiveRoute();
            bool usable=route && !(route->State().mFlags18&0x41) && !route->State().mRemainingTicks;
            bool path=(!s.mUnknown09 || usable) && (a.mRoutes[0] || a.mRoutes[1]) &&
                      !(a.mSteering.mFlags4D&1);
            if (path && !usable) {
                if (a.mBucketId==0xffff) continue;
                SetGroupSlots(group,false);
                return true;
            }
            if ((center.x || center.z) && Squared(a.mCell,center)>=2500.f) continue;
            float distance=Squared(goal,a.mCell);
            if (path) {
                auto& grid=*route->State().mDirections;
                if (!grid.Contains(a.mCell) || !(grid.At(a.mCell)&16)) continue;
                unsigned cost=RouteCostAt(*route,a.mAgentId,a.mCell);
                if (cost>bestCost || (cost==bestCost && distance>=bestDistance)) continue;
                bestCost=cost;
                // Only the direct comparison updates the distance bound.
            } else {
                if (distance>=bestDistance) continue;
                bestDistance=distance;
                bestCost=0;
            }
            candidate=&a;
        }
        if (moving) {
            s.mUnknown64=(maxX-minX)*.5f;
            s.mUnknown68=std::clamp(s.mUnknown68,-s.mUnknown64,s.mUnknown64);
        }
    }
    ApplySpeed(group,speeds);
    if (!moving) candidate=s.mSlots[s.mOrder.front()].mAgent;
    if (!candidate) return true;
    ClearGroupRoute(group);
    group.mLeader=candidate;
    if (!(group.mPlacementFlags&1) && (group.mFlags&2)) ResetGroupRoute(group);
    return false;
}
} // namespace Moho

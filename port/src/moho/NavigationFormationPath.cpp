#include "NavigationDirections.h"
#include "NavigationFormation.h"
#include "NavigationGoal.h"
#include "NavigationGroupRoute.h"
#include "NavigationLayout.h"
#include "CommandGroups.h"
#include "AimMath.h"
#include "PathSearch.h"
#include "RotationMath.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <climits>
#include <limits>

namespace Moho {
namespace {
using Cell=SOCellPos;
using Vec=SCoordsVec2;
using Group=NavigationGroup;
bool Same(Cell a,Cell b) { return a.x==b.x && a.z==b.z; }
Cell CellOf(Vec p) { return TruncatedCell({p.x,0,p.z}); }
Vec Point(Cell p) { return {float(p.x),float(p.z)}; }
Vec Forward(float heading) {
    double h=gpg::LoadX87(heading);
    return {float(draw::Sine(h)),float(draw::Cosine(h))};
}

void Turn(Group& group,float limit) {                                         // 0xb3c950
    float& heading=group.mState.mHeading;
    float desired=group.mHeading;
    constexpr float pi=3.14159274f;
    float delta=desired-heading;
    if (delta>pi) delta-=pi*2.f;
    else if (delta< -pi) delta+=pi*2.f;
    if (delta>=-.001f && delta<=.001f) {
        heading=desired;
        return;
    }
    float step=delta*limit;
    if (delta>0) {
        if (step>limit) step=limit;
        else if (step<.01f) step=std::min(delta,.01f);
    } else {
        if (step< -limit) step=-limit;
        else if (step>-.01f) step=std::max(delta,-.01f);
    }
    heading=draw::WrapAngle(heading+step);
}

void SetLookAhead(Group& group,Vec direction) {
    float reach=group.mForwardDistance;
    if (reach<5.f) reach*=4.f;
    group.mForwardPoint={group.mLeaderPosition.x+direction.x*reach,
                         group.mLeaderPosition.z+direction.z*reach};
}

void ShiftSlots(Group& group,Vec move) {                                      // 0xb3f200
    auto& s=group.mState;
    for (unsigned i:s.mOrder) {
        auto& slot=s.mSlots[i];
        if (!(slot.mFlags35&1)) continue;
        slot.mGoal.x+=move.x;slot.mGoal.z+=move.z;
        slot.mPrevious.x+=move.x;slot.mPrevious.z+=move.z;
    }
}

Cell TraceDirection(const PathGrid& grid,Cell p) {                            // 0xb56860
    Cell current=ClampPathCell(grid,p),prior=p;
    for (unsigned i=0;i<5;++i) {
        auto next=StepDirection(grid,current);
        if (Same(next,current) || Same(next,prior)) return next;
        prior=current;
        current=next;
    }
    return current;
}

// Sum the eight blocked rays, pointing back toward the arriving formation.
// An unobstructed ray has no effect on the new heading.
bool FaceObstacles(Group& group) {                                            // 0xb3ee50
    auto& s=group.mState;
    if (!s.mCosts) return false;
    PathSearch search(*s.mCosts);
    Vec dir=Forward(s.mHeading);
    auto origin=group.mLeaderCell;
    auto back=CellOf({origin.x-dir.x*5.f,origin.z-dir.z*5.f});
    if (!search.LineBlocked(origin,back,254,INT_MAX,0)) return false;
    float span=std::max(group.mUnknown58,5.f);
    Cell sum{};
    for (unsigned i=0;i<16;i+=2) {
        auto ray=PathDirection(i);
        Cell end=CellOf({origin.x+ray.x*span,origin.z+ray.z*span});
        search.BeforeBlock(end,origin,end,254);
        sum.x=std::int16_t(sum.x+origin.x-end.x);
        sum.z=std::int16_t(sum.z+origin.z-end.z);
    }
    s.mHeading=float(draw::Atan2(float(sum.x),float(sum.z)));
    return true;
}

bool FinishApproach(Group& group) {                                          // 0xb3f0b0
    auto& s=group.mState;
    group.mPlacementFlags=(group.mPlacementFlags&~2u)|1;
    group.mLeaderPosition=Point(s.mGoalCell);
    group.mLeaderCell=s.mGoalCell;
    s.mUnknown4D=1;
    if (group.mLeader && (group.mLeader->mFlags&1)) return true;
    FaceObstacles(group);
    group.mHeading=s.mHeading;
    if (s.mUnknown44!=std::numeric_limits<float>::max() && s.mHeading!=s.mUnknown44) {
        group.mHeading=s.mHeading=s.mUnknown44;
        s.mUnknown68=0;
    }
    SetLookAhead(group,Forward(s.mHeading));
    SetGroupSlots(group,false);
    UpdateFormationSlots(group);
    return true;
}

bool AdvanceDirect(Group& group,Vec delta,float turn,float dt) {
    auto& s=group.mState;
    if (!s.mUnknown75) return false;
    if (group.mForwardDistance<=.01f)
        group.mForwardDistance=group.mLeader->mSteering.mMaxSpeed;
    group.mHeading=float(draw::Atan2(delta.x,delta.z));
    Vec dir;
    if (s.mHeading!=group.mHeading) {
        s.mFlags60|=2;
        Turn(group,turn*dt);
        dir=Forward(s.mHeading);
    } else {
        s.mFlags60&=~2u;
        float length=float(draw::Sqrt(s.mUnknown48));
        if (length!=0) {
            float scale=1.f/length;
            dir={delta.x*scale,delta.z*scale};
        } else dir={std::numeric_limits<float>::max(),std::numeric_limits<float>::max()};
    }
    float speed=group.mForwardDistance*dt;
    Vec step{dir.x*speed,dir.z*speed};
    auto before=group.mLeaderCell;
    group.mLeaderPosition.x+=step.x;
    group.mLeaderPosition.z+=step.z;
    group.mLeaderCell=CellOf(group.mLeaderPosition);
    if (Same(before,group.mLeaderCell)) {
        ShiftSlots(group,step);
        return true;
    }
    SetLookAhead(group,dir);
    return false;
}

// While a blocked leader is being recovered, first try the route's
// direction grid. The fallback without a route uses the last open cell.
bool Recover(Group& group,Vec& direction) {
    auto& s=group.mState;
    if (group.mLeader && !(group.mLeader->mFlagsA8&1)) {
        ResetGroupRoute(group);
        return false;
    }
    auto route=s.mRoute.lock();
    auto* directions=route ? route->State().mDirections:nullptr;
    Cell next{-1,-1};
    if (directions) {
        auto cell=ClampToPathGrid(*directions,group.mLeaderCell);
        group.mLeaderCell=cell;
        auto step=StepDirection(*directions,cell);
        if (s.mCosts->Contains(step) && s.mCosts->At(step)<254) next=step;
        else if (directions->Contains(s.mPreviousCell)) {
            next=cell;
            if (!PathSearch(*s.mCosts).Adjust(next,s.mPreviousCell,254,20)) return true;
        }
        if (directions->Contains(next)) {
            auto v=PathDirection(directions->At(next));
            s.mHeading=group.mHeading=float(draw::Atan2(v.x,v.z));
        }
        direction=Forward(s.mHeading);
    } else {
        auto cell=group.mLeaderCell,previous=s.mPreviousCell;
        PathSearch(*s.mCosts).AdjustPair(cell,previous,254,20);
        next=s.mPreviousCell;
        direction={float(std::int16_t(next.x-group.mLeaderCell.x)),
                   float(std::int16_t(next.z-group.mLeaderCell.z))};
        NormalizePathDirection(direction);
        s.mHeading=group.mHeading=float(draw::Atan2(direction.x,direction.z));
    }
    group.mLeaderPosition=Point(next);
    group.mLeaderCell=s.mPreviousCell=next;
    return false;
}

bool AdvanceGrid(Group& group,Vec delta,float turn,float dt) {
    auto& s=group.mState;
    if (s.mHeading==group.mHeading) s.mFlags60&=~2u;
    else {
        s.mFlags60|=2;
        Turn(group,turn*dt);
    }
    auto dir=Forward(s.mHeading);
    float speed=group.mForwardDistance;
    auto index=group.mLeader->mSteering.mGroupIndex;
    if (index<s.mSlots.size()) {
        float scale=s.mSlots[index].mUnknown2C;
        if (scale<.8f) speed*=1.f+(1.f-scale*1.25f)*.5f;
    }
    float distance=speed*dt;
    Vec move{dir.x*distance,dir.z*distance};
    auto& p=group.mLeaderPosition;
    p.x+=move.x;p.z+=move.z;
    ClampFormationPosition(*s.mCosts,p);
    auto old=group.mLeaderCell;
    auto cell=group.mLeaderCell=CellOf(p);
    bool blocked=!s.mCosts->Contains(cell) || s.mCosts->At(cell)>=254;
    if (blocked && Recover(group,dir)) return true;
    SetLookAhead(group,dir);
    if (blocked) return false;
    if (Same(old,cell)) {
        ShiftSlots(group,move);
        if (!(group.mPlacementFlags&1)) return true;
    }
    s.mPreviousCell=cell;
    s.mLimit=std::uint8_t(std::min(254,20+s.mCosts->At(cell)));
    auto route=s.mRoute.lock();
    auto* directions=route ? route->State().mDirections:nullptr;
    if (directions && directions->Contains(cell) && !(directions->At(cell)&128)) {
        auto next=TraceDirection(*directions,cell);
        delta={float(next.x-cell.x),float(next.z-cell.z)};
    }
    group.mHeading=float(draw::Atan2(delta.x,delta.z));
    return false;
}
} // namespace

bool AdvanceFormation(NavigationGroup& group,float dt) {                      // 0xb3e5f0
    auto& s=group.mState;
    auto* leader=group.mLeader;
    bool passThrough=false;
    if (leader) {
        auto route=s.mRoute.lock();
        Cell goal=route ? route->State().mGoalCell:leader->mGoalCell;
        if (Same(goal,{-1,-1})) return true;
        bool changed=!Same(s.mGoalCell,{-1,-1}) && !Same(goal,s.mGoalCell);
        if (!changed && !route && (leader->mUnknown28<=1 || leader->mUnknown28==4) &&
            !(leader->mSteering.mFlags4D&1)) {
            if (!leader->ActiveRoute()) return true;
            changed=true;
        }
        if (changed) {
            ClearGroupRoute(group);
            ResetGroupRoute(group);
            return true;
        }
        passThrough=(leader->mFlags&1)!=0;
    }
    if (group.mPlacementFlags&1) return false;
    Vec delta{float(s.mGoalCell.x)-group.mLeaderPosition.x,
              float(s.mGoalCell.z)-group.mLeaderPosition.z};
    s.mUnknown48=delta.x*delta.x+delta.z*delta.z;
    if (s.mUnknown48<=225 && s.mCosts && !passThrough &&
        !PathSearch(*s.mCosts).LineBlocked(group.mLeaderCell,s.mGoalCell,2,INT_MAX,0))
        s.mUnknown48=1;
    if (s.mUnknown48<=s.mUnknown40 || (!passThrough && s.mUnknown48<s.mUnknown5C))
        return FinishApproach(group);
    if (!leader) return true;
    float turn=std::min(leader->mSteering.mTurnRate,4.f);
    return s.mCosts ? AdvanceGrid(group,delta,turn,dt):AdvanceDirect(group,delta,turn,dt);
}

bool TickFormation(NavigationGroup& group,float dt) {                         // 0xb3d8e0
    if (group.mAgentCount<=1) return true;
    if (!(group.mFlags&1)) return false;
    if ((group.mPlacementFlags&1) && CheckFormationArrival(group)) return false;
    if (SelectFormationLeader(group)) return false;
    if (!AdvanceFormation(group,dt)) UpdateFormationSlots(group);
    return false;
}
} // namespace Moho

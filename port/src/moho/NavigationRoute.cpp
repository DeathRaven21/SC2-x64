#include "NavigationRoute.h"
#include "NavigationSteer.h"
#include "NavigationDirections.h"
#include "NavigationGoal.h"
#include "NavigationGroupRoute.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include "CommandGroups.h"
#include "PathSearch.h"
#include "DrawMath.h"
#include <climits>
#include <cstdlib>
#include <stdexcept>

namespace Moho {
namespace {
using Cell=SOCellPos;
bool Same(Cell a,Cell b) { return a.x==b.x && a.z==b.z; }
float DistanceSquared(Cell a,Cell b) {                                        // 0x6bbf60
    float x=float(a.x-b.x),z=float(a.z-b.z);
    return x*x+z*z;
}
Cell Offset(Cell p,int d) { return {std::int16_t(p.x+d),std::int16_t(p.z+d)}; }

void Expand(NavigationRouteState& s,Cell p) {                                // 0xb4ac90
    if (s.mField) s.mField->flags|=1;
    if (Same(s.mStartMin,{})) s.mStartMin=s.mStartMax=p;
    if (p.x<s.mMin.x) s.mStartMin.x=s.mMin.x=p.x;
    else if (p.x>s.mMax.x) s.mStartMax.x=s.mMax.x=p.x;
    if (p.z<s.mMin.z) s.mStartMin.z=s.mMin.z=p.z;
    else if (p.z>s.mMax.z) s.mStartMax.z=s.mMax.z=p.z;
}

void InsertStart(NavigationRouteState& s,std::uint32_t id,Cell p,std::uint16_t cost) {
    Expand(s,p);
    s.mStarts[id]={p,cost};                                                  // 0xb4ad00
}

std::uint16_t CostAt(const NavigationCostField& field,Cell p) {
    auto& grid=field.grid;
    const unsigned size=unsigned(grid.width)*grid.height;
    unsigned index=unsigned(int(p.x)-grid.origin.x)+unsigned(int(p.z)-grid.origin.z)*grid.width;
    if (field.packedCosts && size>=grid.width && index>grid.width && index<size-grid.width) {
        auto* e=field.packedCosts+std::size_t(index)*3;
        return std::uint16_t(e[0]|(e[1]<<8));
    }
    return 0xffff;
}
} // namespace

bool RouteNeedsRefresh(const NavigationRoute& r) {
    return (r.State().mFlags18&0x41) || r.State().mRemainingTicks;
}
void SetRoutePriority(NavigationRoute& r,bool high) {
    auto& s=r.State();
    s.mFlags18=(s.mFlags18&~0x20u)|(high && s.mAllowPriority ? 0x20:0);
    s.mUnknown1A=1;
}

bool AddRouteStart(NavigationRoute& r,std::uint32_t id,Cell p,bool adjust) {
    auto& s=r.State();
    if (adjust) {
        if (s.mRegions && !PathSearch(*s.mRegions).AdjustRegion(p,s.mGoalCell,20)) return false;
        if (!s.mActiveCosts || !PathSearch(*s.mActiveCosts).Adjust(p,s.mGoalCell,254,20)) return false;
    }
    std::uint16_t cost=0xffff;
    auto* grid=s.mPreviousDirections;
    if (!RouteNeedsRefresh(r) && grid && (s.mPreviousFlags&2) && grid->data &&
        grid->Contains(p) && (grid->At(p)&0x10)) {
        double distance=draw::Sqrt(DistanceSquared(p,s.mGoalCell));            // 0xb4a490
        cost=std::uint16_t(unsigned(distance));
    }
    InsertStart(s,id,p,cost);
    return true;
}

bool UpdateRouteStart(NavigationRoute& route,std::uint32_t id,Cell p) {
    auto& s=route.State();
    auto found=s.mStarts.find(id);
    if (found==s.mStarts.end()) InsertStart(s,id,p,0xffff);
    else {
        auto& entry=found->second;
        if (Same(entry.mCell,p)) return false;
        entry.mCell=p;
        if (s.mField) entry.mCost=CostAt(*s.mField,p);
    }
    return true;
}

void RefreshAgentRoute(NavigationAgent& a) {
    if (a.HasGroup()) return;
    auto& first=a.mRoutes[0];
    auto& second=a.mRoutes[1];
    if (!second || !second->State().mDirections) {
        if (first && (first->State().mFlags18&4) &&
            !Same(a.mGoalCell,first->State().mGoalCell) && first->State().mDirections) {
            a.mSteering.mGoal=first->State().mGoal;
            a.mGoalCell=first->State().mGoalCell;
            a.mUnknown28=1;
        }
        return;
    }

    auto current=a.ActiveRoute();
    if (first) {
        if (current==first) {
            DetachRouteStart(*second,a.mAgentId);
            second.reset();
        }
        return;
    }
    auto& s=second->State();
    if (Same(a.mGoalCell,s.mGoalCell) || current!=second) return;
    bool far=(s.mFlags18&4) && DistanceSquared(a.mGoalCell,s.mRequested)>=225.f;
    if (!far && a.mSteering.mDistanceSquared>225.f) return;
    if (!s.mPlanner) throw std::logic_error("navigation route manager unavailable");
    auto next=s.mPlanner->RequestRoute(s.mType,a.mCell,a.mSteering.mGoal,1.f);
    if (!next) return;
    DetachRouteStart(*current,a.mAgentId);
    AddRouteStart(*next,a.mAgentId,a.mCell,false);
    SetRoutePriority(*next,(s.mFlags18&0x20)!=0);
    a.mGoalCell=next->State().mRequested;
    a.mUnknown28=1;
    if (far && a.mSteering.mDistanceSquared>225.f) second=std::move(next);
    else {
        first=std::move(next);
        first->State().mFlags18&=~4u;
    }
}

bool NearestRouteCell(const PathGrid& grid,Cell& result,Cell p) {
    result=p;
    if (grid.width<3 || grid.height<3 || !grid.data) return false;
    Cell lo=ClampPathCell(grid,Offset(p,-20)),hi=ClampPathCell(grid,Offset(p,20));
    int best=INT_MAX;
    for (int z=lo.z;z<hi.z;++z) for (int x=lo.x;x<hi.x;++x) {
        Cell c{std::int16_t(x),std::int16_t(z)};
        if (grid.At(c)&0x10) {
            int d=std::abs(x-p.x)+std::abs(z-p.z);
            if (d<best) { result=c;best=d; }
        }
    }
    return best!=INT_MAX;
}

bool RouteLineBlocked(const PathGrid& grid,Cell a,Cell b) {
    return PathSearch(grid).LineBlocked(a,b,254,INT_MAX,0);
}

bool SetRouteGoal(NavigationRoute& r,SCoordsVec2 goal,Cell& start,bool adjust) {
    auto& s=r.State();
    Cell target=TruncatedCell({goal.x,0,goal.z});
    if (s.mActiveCosts!=s.mCosts && (!s.mActiveCosts || !InPathInterior(*s.mActiveCosts,target)))
        RestoreFullRouteCosts(s);
    if (!s.mActiveCosts || !s.mActiveCosts->data) return false;
    if (!adjust) {
        if (!InPathInterior(*s.mActiveCosts,target) || s.mActiveCosts->At(target)>=254) return false;
    } else {
        auto p=ClampPathCell(s.mRegions ? *s.mRegions:*s.mActiveCosts,target);
        if (s.mRegions) {
            if (!PathSearch(*s.mRegions).AdjustRegions(start,p)) return false;
            s.mRegion=s.mRegions->At(p);
        }
        if (!PathSearch(*s.mActiveCosts).AdjustPair(start,p,254,20)) return false;
        if (!Same(target,p)) {
            goal={float(p.x)+(target.x>p.x ? .999f:0),float(p.z)+(target.z>p.z ? .999f:0)};
            target=p;
        }
    }
    s.mGoal=goal;
    s.mGoalCell=s.mRequested=target;
    s.mMin=Offset(target,-1);
    s.mMax=Offset(target,1);
    s.mStartMin=s.mStartMax={};
    for (auto& e:s.mStarts) Expand(s,e.second.mCell);
    return true;
}

bool RetargetRoute(NavigationRoute& r,SCoordsVec2 goal,Cell& start) {
    auto& s=r.State();
    if (!(s.mFlags18&4)) return false;
    if (!Same(s.mRequested,{-1,-1}) && Same(s.mGoalCell,TruncatedCell({goal.x,0,goal.z})))
        return true;
    if (!SetRouteGoal(r,goal,start,true)) return false;
    s.mFlags18|=0x40;
    return true;
}

bool RecheckRouteGoal(NavigationRoute& r) {
    auto& s=r.State();
    auto p=s.mStarts.empty() ? TruncatedCell({s.mGoal.x,0,s.mGoal.z}):FirstRouteStart(r);
    return SetRouteGoal(r,s.mGoal,p,true);
}

bool CanUseRoute(const NavigationRoute& r,Cell cell) {
    auto& s=r.State();
    Cell out{};
    if (RouteNeedsRefresh(r))
        return !s.mRegions || PathSearch(*s.mRegions).NearestRegion(out,cell,{-1,-1},s.mRegion,255,3);
    auto* grid=s.mPreviousDirections;
    if (!grid || !grid->data) return false;
    if (!grid->Contains(cell)) {
        // The flagged full-map buffer assumes every cell is addressable.
        // Avoid indexing it with an invalid coordinate.
        if (!(s.mPreviousFlags&1)) return true;
    } else if (grid->At(cell)&0x10) return true;
    return NearestRouteCell(*grid,out,cell);
}

void EstimateRouteWork(NavigationRoute& r) {
    auto& s=r.State();
    std::int16_t x,z;
    if (s.mStarts.empty()) {
        auto p=s.mActiveCosts->origin;
        x=std::int16_t(std::abs(p.x-s.mGoalCell.x)+5);
        z=std::int16_t(std::abs(p.z-s.mGoalCell.z)+5);
    } else {
        x=std::int16_t(s.mMax.x-s.mMin.x+6);
        z=std::int16_t(s.mMax.z-s.mMin.z+6);
    }
    s.mExtent=std::max(x,z);
    s.mEstimate=int(unsigned(s.mExtent*s.mExtent)*5);
}

void SetRouteDelay(NavigationRoute& r,std::uint8_t extra) {
    EstimateRouteWork(r);
    auto& s=r.State();
    int n=s.mEstimate/40000;
    if (n>10) n=int(float(n)*1.5f);
    auto delay=std::uint8_t(std::min(n+1,100)+extra);
    s.mDelayTicks=s.mRemainingTicks=delay;
    if (s.mDirections && Same(s.mGoalCell,s.mRequested)) {
        auto scaled=delay<=10 ? delay*2:int(float(delay)*1.5f)&255;
        s.mRemainingTicks=std::uint8_t(std::min(scaled,100));
    }
}

Cell FirstRouteStart(const NavigationRoute& r) {
    const auto& starts=r.State().mStarts;
    return starts.empty()?Cell{-1,-1}:starts.begin()->second.mCell;
}

unsigned RouteDirectionId(const NavigationRoute& r) {
    const auto& s=r.State();
    return s.mDirectionStorage && s.mDirections==&s.mDirectionStorage->grid
        ? s.mDirectionStorage->id : 0;
}

Cell RouteStart(const NavigationRoute& r,std::uint32_t id) {
    auto& starts=r.State().mStarts;
    auto it=starts.find(id);
    return it==starts.end() ? Cell{-1,-1}:it->second.mCell;
}

bool ApplyRoute(NavigationAgent& a,std::shared_ptr<NavigationRoute> r) {
    if (!r || !CanUseRoute(*r,a.mCell)) return false;
    auto& route=r->State();
    SetSteeringGoal(a,route.mGoal);
    auto& s=a.mSteering;
    s.mFlags4D&=~1u;
    a.mGoalCell=route.mGoalCell;
    s.mFlags74=(s.mFlags74&~1u)|unsigned(s.mDistanceSquared>400.f);
    if (auto group=a.mGroup.lock()) {
        ActivateGroupRoute(*group,r);
        a.mRoutes[1]=r;
        route.mReuseRadius=0;
    } else if (s.mDistanceSquared>225.f) a.mRoutes[1]=r;
    else {
        a.mRoutes[0]=r;
        route.mReuseRadius=0;
        route.mFlags18&=~4u;
    }
    AddRouteStart(*r,a.mAgentId,a.mCell,true);
    return true;
}

bool TryReuseRoute(NavigationAgent& a,EPathMoveType type,SCoordsVec2 goal) {
    auto cell=TruncatedCell({goal.x,0,goal.z});
    if (Same(a.mGoalCell,cell) && (a.mRoutes[1] || a.mRoutes[0])) return true;
    if (a.mSteering.mFlags21&1) {
        a.mSteering.mGoal={goal.x,gpg::LoadX87(goal.z)};
        a.mGoalCell=cell;
        return true;
    }
    auto group=a.mGroup.lock();
    auto route=group && !(a.mMotionFlags&1) ? group->mState.mRoute.lock():a.FirstRoute(); // 0x65f940
    return route && type==route->State().mType && RetargetRoute(*route,goal,a.mCell) &&
        ApplyRoute(a,route);
}
} // namespace Moho

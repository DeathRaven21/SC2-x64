#include "NavigationObstacles.h"
#include "NavigationManager.h"
#include "NavigationSteer.h"
#include "PathSearch.h"
#include <algorithm>

namespace Moho {
namespace {
using Cell=SOCellPos;

bool Inside(Cell p,Cell low,Cell high) {
    return low.x<=p.x && p.x<=high.x && low.z<=p.z && p.z<=high.z;
}
} // namespace

void DisplaceNavigationAgent(NavigationAgent& a,Cell center,Cell low,Cell high) {
    a.mPositionFlags|=3;
    if (high.x-low.x<=2 || high.z-low.z<=2) return;
    ++low.x;
    ++low.z;
    --high.x;
    --high.z;
    auto p=a.mCell;
    if (a.mCosts && PathSearch(*a.mCosts).MoveOutside(p,center,low,high,101,20)) {
        a.SetPosition({float(p.x),a.mPosition.y,float(p.z)},true);
        if (auto route=a.FirstRoute()) route->State().mFlags18|=0x40;
    } else {
        StopNavigationAgent(a,false,true);
    }
}

void AppendRouteObstacle(NavigationRoute& route,Cell low) {
    auto& v=route.State().mObstacles;
    if (v.size()==v.capacity())                                                // 0xb4ee80, 0xb51ef0
        v.reserve(v.size()+std::max<std::size_t>(v.size()/2,1));
    v.push_back(low);
}

void NavigationObstacles::AdjustGroups(NavigationGroupPlanner& groups,Cell center,Cell low,Cell high) {
    auto* manager=dynamic_cast<NavigationManager*>(&groups);
    if (!manager) return;

    // Collect first, since SetPosition can change spatial buckets.
    std::vector<NavigationAgent*> found;
    manager->InRectangle(found,{float(low.x),float(low.z)},
        {float(std::uint16_t(high.x-low.x)),float(std::uint16_t(high.z-low.z))});
    for (auto* agent:found) DisplaceNavigationAgent(*agent,center,low,high);

    // A registered source can be inside the footprint even after its agent
    // has left. The original uses inclusive upper bounds in this second pass.
    for (auto id:manager->AgentOrder()) {
        auto* a=manager->Agent(id);
        auto route=a->FirstRoute();
        if (!route) continue;
        auto source=RouteStart(*route,a->mAgentId);
        if ((source.x!=-1 || source.z!=-1) && Inside(source,low,high))
            UpdateRouteStart(*route,a->mAgentId,a->mCell);
    }
}

void NavigationObstacles::AdjustAgents(Cell center,Cell low,Cell high) {
    for (auto id:mPaths.Order()) {
        auto& r=*mPaths.Route(id);
        auto& s=r.State();
        auto goal=s.mGoalCell;
        if (Inside(goal,low,high)) {
            if (s.mActiveCosts && PathSearch(*s.mActiveCosts).MoveOutside(goal,center,low,high,20,20)) {
                auto saved=s.mFlags18&4;
                s.mFlags18|=4;
                RetargetRoute(r,{float(goal.x),float(goal.z)},goal);
                s.mFlags18=(s.mFlags18&~4u)|saved;
            } else {
                RecheckRouteGoal(r);
            }
            s.mFlags18|=0x40;
        } else if (!(s.mFlags18&0x40) && (!s.mDirections || s.mDirections->Contains(center))) {
            AppendRouteObstacle(r,low);
        }
    }
}
} // namespace Moho

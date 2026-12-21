#include "FlightNavigation.h"
#include "CommandGroups.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "Sim.h"
#include <climits>
#include <cstdlib>

namespace Moho {
bool FlightGoal(NavigationAgent& agent,SCoordsVec2& position,SCoordsVec2& direction) {
    if (agent.mMotionFlags&1) return false;
    auto facing=[&](SCoordsVec2 point) {
        SCoordsVec2 v{point.x-agent.mPosition.x,point.z-agent.mPosition.z};
        NormalizePathDirection(v);
        return v;
    };
    if (auto group=agent.mGroup.lock()) {
        auto& slots=group->mState.mSlots;
        auto index=agent.mSteering.mGroupIndex;
        if (index>=slots.size() || !(slots[index].mFlags35&1)) return false;
        auto& slot=slots[index];
        // The slot can supply two different positions. Facing always uses
        // the previous one, including when the destination is the new goal.
        position=(group->mPlacementFlags&1) || !(group->mFlags&1) ? slot.mGoal:slot.mPrevious;
        direction=facing(slot.mPrevious);
    } else {
        position=agent.mSteering.mGoal;
        if (agent.mSteering.mFlags4D&1) {
            auto v=facing(position);
            agent.mFacingX=v.x;
            agent.mFacingZ=v.z;
        }
        direction={agent.mFacingX,agent.mFacingZ};
    }
    return true;
}

bool FindDryCell(const Sim& sim,SOCellPos& cell) {
    if (!PathWater(sim,cell.x,cell.z)) return true;
    auto* regions=sim.mPathGrids ? sim.mPathGrids->Regions(PMT_Land_Small_Water_Surface):nullptr;
    if (!regions) return false;
    cell=ClampPathCell(*regions,cell);
    auto current=regions->At(cell);
    if (current!=255)
        return PathSearch(*regions).NearestRegion(cell,cell,{-1,-1},255,current,40);

    // A blocked region falls back to a 20 by 20 search of height samples.
    // The first cell at the best Manhattan distance wins.
    auto origin=cell;
    int best=INT_MAX;
    for (int z=-20;z<=18;z+=2) for (int x=-20;x<=18;x+=2) {
        int distance=std::abs(x)+std::abs(z);
        SOCellPos p{std::int16_t(origin.x+x),std::int16_t(origin.z+z)};
        if (distance<best && !PathWater(sim,p.x,p.z)) {
            best=distance;
            cell=p;
        }
    }
    return best<INT_MAX;
}

bool FindLandingSite(const Sim& sim,gpg::Vector3& destination) {
    auto original=TruncatedCell(destination);
    auto cell=original;
    if (!FindDryCell(sim,cell)) return false;
    auto* costs=sim.mPathGrids ? sim.mPathGrids->Costs(PMT_Land_Small_Water_Surface):nullptr;
    if (!costs) return false;
    if (costs->At(cell)>10) {
        PathSearch search(*costs);
        // Even on failure Nearest writes the midpoint of its clipped
        // search area. The less restrictive retry starts at that midpoint.
        if (!search.Nearest(cell,cell,{-1,-1},11,40) &&
            !search.Nearest(cell,cell,{-1,-1},254,40)) return false;
    }
    if (cell.x!=original.x || cell.z!=original.z) {
        destination.x=float(cell.x);
        destination.z=float(cell.z);
    }
    return true;
}
} // namespace Moho
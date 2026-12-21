#pragma once
#include "../src/moho/CommandPath.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "cmdpath_fixture.h"
#include <algorithm>

namespace cmdpath {
using namespace Moho;
struct Native {
    Unit actor;
    Sim sim;
    HeightMap heights{width-1,height-1};
    STIMap map{heights};
    PathGrids grids;
    PathGrid regions[layers]{},costs[layers]{};
    Native() {
        if (PathAllowed(sim,0,0,PMT_Land_Medium,254)) std::abort();
        sim.mMap=&map;sim.mPathGrids=&grids;
        for (U j=0;j<layers;++j) {
            grids.regions.push_back(regions+j);
            grids.costs.push_back(costs+j);
        }
    }
    void Query(Data& d) {
        std::copy_n(d.heights,area,heights.Data());
        SOCellPos origin{std::int16_t(d.originX),std::int16_t(d.originZ)};
        for (U j=0;j<layers;++j) {
            regions[j]={width,height,origin,d.regions[j]};
            costs[j]={width,height,origin,d.costs[j]};
        }
        map.SetWater(d.water,d.level);sim.mWaterChecks=d.check;
        actor.mUnitVariable.mMovement=ERuleBPUnitMovementType(d.mode);
        actor.mUnitVariable.mPathMove=EPathMoveType(d.type);
        Show(grids.Regions(EPathMoveType(d.lookup))!=nullptr);
        Show(grids.Costs(EPathMoveType(d.lookup))!=nullptr);
        Show(PathWater(sim,d.x,d.z));
        Show(PathAllowed(sim,d.x,d.z,EPathMoveType(d.type),d.limit));
        Show(PathAllowed(sim,d.x,d.z,actor,d.limit));
    }
};
} // namespace cmdpath

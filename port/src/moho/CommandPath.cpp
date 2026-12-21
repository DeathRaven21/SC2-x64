#include "CommandPath.h"
#include "CommandGroups.h"
#include "STIMap.h"
#include "Unit.h"

namespace Moho {
bool PathGrid::Contains(SOCellPos p) const {
    auto x=std::int16_t(p.x-origin.x),z=std::int16_t(p.z-origin.z);
    return x>=0 && z>=0 && x<width && z<height;
}

std::uint8_t PathGrid::At(SOCellPos p) const {
    // The bounds query subtracts in 16 bits, but the index arithmetic
    // sign-extends the individual coordinates before subtracting.
    int x=p.x-origin.x,z=p.z-origin.z;
    if (!data || x<0 || z<0 || x>=width || z>=height) return 0xff;
    return data[std::size_t(z)*width+x];
}

const PathGrid* PathGrids::Regions(EPathMoveType type) const {
    auto i=std::uint8_t(type);
    return i<regions.size()?regions[i]:nullptr;
}
const PathGrid* PathGrids::Costs(EPathMoveType type) const {
    auto i=std::uint8_t(type);
    return i<costs.size()?costs[i]:nullptr;
}

bool PathConnected(const Sim& sim,EPathMoveType type,SOCellPos from,SOCellPos to) {
    return PathConnected(sim.mPathGrids,type,from,to);
}

bool PathConnected(const PathGrids* grids,EPathMoveType type,SOCellPos from,SOCellPos to) {
    if (type==PMT_Air) return true;
    auto* regions=grids?grids->Regions(type):nullptr;
    return regions && SamePathRegion(*regions,from,to);
}

bool PathWater(const Sim& sim,int x,int z) {
    return sim.mWaterChecks && sim.mMap && sim.mMap->WaterElevation()>=sim.mMap->TerrainSample(x,z);
}

bool PathAllowed(const Sim& sim,int x,int z,EPathMoveType type,std::uint8_t limit) {
    return PathAllowed(sim.mPathGrids,x,z,type,limit);
}

bool PathAllowed(const PathGrids* grids,int x,int z,EPathMoveType type,std::uint8_t limit) {
    if (x<0 || z<0 || type==PMT_Invalid) return false;
    if (type==PMT_Air) return true;
    SOCellPos p{std::int16_t(x),std::int16_t(z)};
    auto* regions=grids?grids->Regions(type):nullptr;
    if (!regions || !regions->Contains(p) || !regions->Passable(p)) return false;
    auto* costs=grids->Costs(type);
    return costs && costs->At(p)<limit;
}

bool PathAllowed(const Sim& sim,int x,int z,const Unit& unit,std::uint8_t limit) {
    if (x<0 || z<0) return false;
    switch (unit.mUnitVariable.mMovement) {
    case RULEUMT_Air: return true;
    case RULEUMT_Land:
        if (PathWater(sim,x,z)) return false;
        break;
    case RULEUMT_Water:
    case RULEUMT_SurfacingSub:
        if (!PathWater(sim,x,z)) return false;
        break;
    default: break;
    }
    return PathAllowed(sim,x,z,unit.mUnitVariable.mPathMove,limit);
}
} // namespace Moho

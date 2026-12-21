#include "CommandBoarding.h"
#include "BuildOccupancy.h"
#include "CommandDestination.h"
#include "EntitySpatial.h"
#include "NavigationGoal.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
bool BoardingSearch(Unit& passenger,Unit& carrier,SOCellPos& cell,bool hull) {
    auto* sim=passenger.mSim;
    if (!sim || !sim->mMap || !sim->mOccupancy || !passenger.mArmy ||
        !passenger.GetFootprint()) return false;
    auto& world=*sim->mOccupancy;
    auto& fp=*passenger.GetFootprint();
    bool full=passenger.mArmy->Flag194();
    int left,right,top,bottom;
    auto* collision=carrier.mSpatial ? carrier.mSpatial->collision.get():nullptr;
    if (hull) {
        if (!collision) return false;
        auto& bounds=carrier.mSpatial->bounds;
        left=int(std::floor(bounds.low.x))-fp.mSizeX;
        right=int(std::ceil(bounds.high.x))+1;
        top=int(std::floor(bounds.low.z))-fp.mSizeZ;
        bottom=int(std::ceil(bounds.high.z))+1;
    } else {
        auto* other=carrier.GetFootprint();
        if (!other) return false;
        left=cell.x-fp.mSizeX;
        right=cell.x+other->mSizeX;
        top=cell.z-fp.mSizeZ;
        bottom=cell.z+other->mSizeZ;
    }

    // On larger mobile carriers the usable band follows the collision
    // surface, not the rectangular cells around the footprint.
    draw::Box3f inner{{},{{1,0,0},{0,1,0},{0,0,1}},
                      {(fp.mSizeX+1)*.5f,1000.f,(fp.mSizeZ+1)*.5f}};
    auto outer=inner;
    outer.extent.x+=1;
    outer.extent.z+=1;
    auto margin=float(fp.MaxDimension());
    bool found=false;
    float best=std::numeric_limits<float>::infinity();
    for (int z=top;z<=bottom;++z) {
        int stride=(hull || z==top || z==bottom) ? 1:std::max(1,right-left);
        for (int x=left;x<=right;x+=stride) {
            SOCellPos p{std::int16_t(x),std::int16_t(z)};
            gpg::Vector3 center{p.x+fp.mSizeX*.5f,0,p.z+fp.mSizeZ*.5f};
            if (!WithinMap(*sim->mMap,center,margin,full) ||
                !world.PathLayers(p,fp,passenger.mVariable.mLayer)) continue;
            if (hull) {
                float depth;
                inner.center=outer.center=center;
                if (!collision->IntersectBox(outer,depth) ||
                    collision->IntersectBox(inner,depth)) continue;
            }
            if (!CommandAreaClear(passenger,fp.Bounds(p)) ||
                !CommandUnitsClear(world,p,&passenger,&carrier)) continue;
            found=true;
            auto delta=center-passenger.GetPosition();
            float dist=delta.x*delta.x+delta.z*delta.z;
            // The first valid cell in row order wins equal distances.
            if (dist<best) {
                best=dist;
                cell=FootprintCell(fp,center);
            }
        }
    }
    return found;
}
} // namespace

bool FindBoardingCell(Unit& passenger,Unit& carrier,SOCellPos& cell) {
    return BoardingSearch(passenger,carrier,cell,false);
}
bool FindHullBoardingCell(Unit& passenger,Unit& carrier,SOCellPos& cell) {
    return BoardingSearch(passenger,carrier,cell,true);
}
} // namespace Moho

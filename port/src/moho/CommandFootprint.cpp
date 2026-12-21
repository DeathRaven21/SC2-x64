#include "CommandFootprint.h"
#include "BuildOccupancy.h"
#include "CommandDestination.h"
#include "Sim.h"
#include "Unit.h"

namespace Moho {
bool CellIntersects(const gpg::Rect2i& r,SOCellPos p,bool strict) {
    if (r.x0>=r.x1 || r.y0>=r.y1) return false;
    if (strict) return r.x0<p.x+1 && p.x<r.x1 && r.y0<p.z+1 && p.z<r.y1;
    return r.x0<=p.x+1 && p.x<=r.x1 && r.y0<=p.z+1 && p.z<=r.y1;
}

bool FootprintPathClear(const BuildOccupancy& world,const Unit& unit,SOCellPos start,SOCellPos end) {
    const auto* fp=unit.GetFootprint();
    if (!fp) return false;
    auto line=[&](float x,float z) {
        return world.PathClear(start,end,{x,z},*fp,unit.mVariable.mLayer);
    };
    if (start.x==end.x || start.z==end.z) return line(.5f,.5f);
    // Trace opposite corners perpendicular to the slope. Test the low-X
    // corner first so a blocked edge short-circuits the second trace.
    if ((start.x<end.x)==(start.z<end.z)) return line(.1f,.9f) && line(.9f,.1f);
    return line(.1f,.1f) && line(.9f,.9f);
}

bool UnitPathClear(const Unit& unit,const gpg::Vector3& destination) {
    auto* world=unit.mSim ? unit.mSim->mOccupancy:nullptr;
    auto* fp=unit.GetFootprint();
    if (!world || !fp) return false;
    auto cell=[&](const gpg::Vector3& v) {
        return SOCellPos::FromCenter({v.x,v.z},fp->mSizeX,fp->mSizeZ);
    };
    return FootprintPathClear(*world,unit,cell(unit.GetPosition()),cell(destination));
}

bool CommandCenterClear(const BuildOccupancy& world,const Unit& unit,SCoordsVec2 center) {
    auto* fp=unit.GetFootprint();
    if (!fp) return false;
    return CommandUnitsClear(world,SOCellPos::FromCenter(center,fp->mSizeX,fp->mSizeZ),&unit);
}

bool UnitPositionClear(const Unit& unit) {
    if (unit.mUnknown9AF && unit.mVariable.mLayer==LAYER_Air) return true;
    auto* world=unit.mSim ? unit.mSim->mOccupancy:nullptr;
    auto* fp=unit.GetFootprint();
    if (!world || !fp) return false;
    const auto& p=unit.GetPosition();
    SCoordsVec2 center{p.x,p.z};
    auto cell=SOCellPos::FromCenter(center,fp->mSizeX,fp->mSizeZ);
    return CommandAreaClear(unit,fp->Bounds(cell)) && CommandCenterClear(*world,unit,center);
}
} // namespace Moho

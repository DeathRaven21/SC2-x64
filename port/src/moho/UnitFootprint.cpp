#include "UnitLifecycle.h"
#include "BuildOccupancy.h"
#include "GridLine.h"
#include "NavigationGoal.h"
#include "Sim.h"
#include "StructureObstacle.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
namespace {
void Mark(const BuildOccupancy& view,const RUnitBlueprint& bp,const gpg::Vector3& p,
          SOCellPos origin,bool occupied) {
    const auto& rects=bp.mPhysics.mOccupyRects;
    if (rects.empty()) {
        view.MarkFootprint(bp.mFootprint,origin,occupied);
        return;
    }
    // Offsets precede half-sizes. The additions on the upper edges use
    // the reverse operand order from the subtractions on the lower edges.
    for (std::size_t i=0;i+3<rects.size();i+=4) {
        float x=rects[i],z=rects[i+1],sx=rects[i+2],sz=rects[i+3];
        gpg::Rect2i area{FloorToInt(x+p.x-sx+.5f),FloorToInt(p.z+z-sz+.5f),
                         FloorToInt(p.x+sx+x+.5f),FloorToInt(p.z+sz+z+.5f)};
        view.MarkFootprint(bp.mFootprint,area,occupied);
    }
}
} // namespace

void Unit::AddPathBlocker() {
    if (EnsureLifecycle().mObstacleInstalled) return;
    auto* bp=GetUnitBlueprint();
    if (!bp || !mSim || !mSim->mOccupancy) return;
    // The origin uses the active footprint but the extents always use the
    // primary footprint. The caller decides when to mark +0x9ab as owned.
    auto cell=FootprintCell(*GetFootprint(),GetPosition());
    Mark(*mSim->mOccupancy,*bp,GetPosition(),cell,true);
    mLifecycle->mObstacleInstalled=ApplyStructureObstacle(*mSim,*bp,bp->mFootprint.Bounds(cell));
}

void Unit::RemovePathBlocker() {
    auto* bp=GetUnitBlueprint();
    if (!mLifecycle || !bp || !mSim) return;
    auto cell=FootprintCell(bp->mFootprint,GetPosition());
    if (mLifecycle->mFootprintMarked) {
        if (mSim->mOccupancy) Mark(*mSim->mOccupancy,*bp,GetPosition(),cell,false);
        mLifecycle->mFootprintMarked=false;
    }
    if (mLifecycle->mObstacleInstalled) {
        RemoveStructureObstacle(*mSim,cell);
        mLifecycle->mObstacleInstalled=false;
    }
}
} // namespace Moho

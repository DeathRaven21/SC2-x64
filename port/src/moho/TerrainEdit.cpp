#include "TerrainEdit.h"
#include "BuildOccupancy.h"
#include "HeightMap.h"
#include "PointBoxDistance.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimulationControl.h"
#include "Unit.h"
#include "UnitMotion.h"
#include <algorithm>

namespace Moho {
HeightMap& STIMap::MutableHeights() const {
    // A simulation launched over a borrowed read-only height field must
    // leave the caller's samples untouched. Subsequent edits and frames
    // share the same mutable backing as a map loaded from disk.
    if (!mOwned) {
        mOwned=std::make_shared<HeightMap>(*mHeights);
        mHeights=mOwned.get();
    }
    return *mOwned;
}

void STIMap::FillHeights(gpg::Rect2i rect,float height) const {
    MutableHeights().Fill(rect,height);
}

void FlattenMapRect(Sim& sim,gpg::Rect2i rect,float height) {
    if (!sim.mMap) return;
    const auto& map=*sim.mMap;
    // 0x87ea63 uses unsigned upper-bound comparisons, then signed
    // comparisons to reject empty rectangles.
    rect.x1=int(std::min(unsigned(map.Width()),unsigned(rect.x1)+1));
    rect.y1=int(std::min(unsigned(map.Height()),unsigned(rect.y1)+1));
    if (rect.x0>=rect.x1 || rect.y0>=rect.y1) return;
    map.FillHeights(rect,height);
    rect.x0=std::max(0,int(unsigned(rect.x0)-1));
    rect.y0=std::max(0,int(unsigned(rect.y0)-1));
    auto& state=SIM_Control(sim);
    state.mFrameRects.push_back(rect);
    state.mSavedRects.push_back(rect);
    if (!sim.mOccupancy) return;

    // The original search uses the full span as each horizontal extent.
    const auto axes=draw::RotationAxes({0,0,0,1});
    const gpg::Vector3 center{.5f*float(int(unsigned(rect.x0)+rect.x1)),0,
                               .5f*float(int(unsigned(rect.y0)+rect.y1))};
    const gpg::Vector3 extent{float(rect.x1-rect.x0),100,float(rect.y1-rect.y0)};
    const auto box=draw::LoadBox(center,axes.row,extent);
    gpg::fastvector_n<SpatialHit,10> hits;
    sim.mOccupancy->QueryOrientedBox(box,0x100,hits);
    for (auto& hit:hits) {
        auto* unit=hit.entity->AsUnit();
        if (!unit || unit->IsDead() || unit->IsDestroyed()) continue;
        auto layer=unit->mVariable.mLayer;
        if (layer!=LAYER_Land && layer!=LAYER_Seabed) continue;
        if (unit->mUnitMotion) unit->mUnitMotion->mUnknown90=true;
        else state.Actions().WarpUnit(*unit,VTransform::Load(unit->GetTransform()));
    }
}
} // namespace Moho

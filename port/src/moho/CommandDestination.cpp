#include "CommandDestination.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CommandGroups.h"
#include "GameRules.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitNavigation.h"
#include "gpg/RectOps.h"
#include <algorithm>
#include <limits>

namespace Moho {
bool CommandAreaClear(const Unit& unit,gpg::Rect2i area) {
    const auto* occupancy=unit.mSim ? unit.mSim->mOccupancy : nullptr;
    auto* bits=occupancy ? occupancy->reserved : nullptr;
    if (!bits) return false;
    auto held=unit.mReservedArea;
    // The original compares the coarse grid rectangles and restores the
    // entire reservation, even if individual bits used to be clear.
    bool empty=SpatialArea::FromRect(held)==SpatialArea::FromRect(gpg::Rect2i{});
    if (!empty) BuildOccupancy::Fill(*bits,held,false);
    bool clear=!BuildOccupancy::Any(*bits,area);
    if (!empty) BuildOccupancy::Fill(*bits,held,true);
    return clear;
}

bool CommandUnitsClear(const BuildOccupancy& world,SOCellPos cell,
                       const Unit* mover,const Unit* ignored) {
    if (!mover || !mover->mSim || !mover->GetFootprint()) return false;
    auto* rules=mover->mSim->mRules;
    if (!rules) return false;
    const auto& ferry=rules->LookupCategory("FERRYBEACON");
    const auto& staging=rules->LookupCategory("PODSTAGINGPLATFORM");
    auto& fp=*mover->GetFootprint();
    int side=std::max(fp.mSizeX,fp.mSizeZ);
    gpg::fastvector_n<SpatialHit,10> hits;
    world.QueryUnitBounds({{float(cell.x),-1000.f,float(cell.z)},
                           {float(cell.x+side),1000.f,float(cell.z+side)}},hits);
    for (const auto& hit:hits) {
        auto* other=hit.entity ? hit.entity->AsUnit() : nullptr;
        if (!other || other==ignored || other==mover || other->IsDead() ||
            other->IsBeingBuilt() || other->mVariable.mLayer==LAYER_Air) continue;
        if (mover->mVariable.mLayer==LAYER_Sub && other->mVariable.mLayer!=LAYER_Sub) continue;
        auto* bp=other->GetUnitBlueprint();
        auto member=[&](const EntityCategory& cat) {
            return bp && cat.mSet.Contains(unsigned(bp->mBlueprintOrdinal));
        };
        if (member(ferry) && other->mRelatedUnit.Get()==mover) continue;
        if (!other->mTransport || member(staging)) {
            auto velocity=other->GetVelocity();
            if (mover->mTransport && (draw::CompareVectorBytes(velocity,{}) ||
                                      mover->HasState(UNITSTATE_TransportLoading))) continue;
        }
        if (!other->HasState(UNITSTATE_Attached)) return false;
    }
    return true;
}

bool AdjustCommandDestination(Unit& unit,gpg::Vector3& point,const gpg::Rect2f& excluded,
                              bool fullMap,int step) {
    auto* sim=unit.mSim;
    auto* bp=unit.GetUnitBlueprint();
    if (!sim || !sim->mMap || !bp) return false;
    auto& map=*sim->mMap;
    auto aboveWater=[&] { return map.TerrainHeight(point.x,point.z)>map.WaterElevation(); };
    bool flying=bp->mAir.mCanFly;
    bool valid=!flying || aboveWater();
    if (unit.mNavigationAgent) {
        auto* grid=AgentCosts(*unit.mNavigationAgent);
        if (!grid && sim->mPathGrids && !sim->mPathGrids->costs.empty())
            grid=sim->mPathGrids->costs.front();
        if (grid) {
            auto cell=ClampPathCell(*grid,TruncatedCell(point));
            if (!valid || grid->At(cell)>50) {
                PathSearch search(*grid);
                SOCellPos next{};
                unsigned span=flying ? 20 : 10;
                if (!search.Nearest(next,cell,{-1,-1},11,span) &&
                    !search.Nearest(next,cell,{-1,-1},254,span)) return false;
                point.x=float(next.x);
                point.z=float(next.z);
                if (!valid) valid=aboveWater();
            }
        }
    }
    if (flying) return valid;
    if (!sim->mOccupancy) return false;
    auto& world=*sim->mOccupancy;
    auto fp=*unit.GetFootprint();
    int size=std::max(fp.mSizeX,fp.mSizeZ);
    if (step<1) step=2*size;
    auto allowed=[&](SOCellPos cell,const gpg::Vector3& center) {
        // Only the anchor cell touches the exclusion test. The occupancy
        // and reservation checks cover the complete footprint.
        gpg::Rect2f anchor{float(cell.x),float(cell.z),float(cell.x+1),float(cell.z+1)};
        return !gpg::Intersects(excluded,anchor) && WithinMap(map,center,float(size),fullMap) &&
               world.PathLayers(cell,fp,unit.mVariable.mLayer) &&
               CommandAreaClear(unit,fp.Bounds(cell)) && CommandUnitsClear(world,cell,&unit);
    };
    auto start=FootprintCell(fp,point);
    if (allowed(start,point)) return true;
    // Complete the last ring even if the budget expires partway through.
    // Strict comparison gives X-major traversal order priority on ties.
    for (int radius=1,tried=0;tried<900;++radius) {
        float nearest=std::numeric_limits<float>::infinity();
        bool found=false;
        for (int x=-radius;x<=radius;++x) {
            int stride=x==-radius || x==radius ? 1 : radius*2;
            for (int z=-radius;z<=radius;z+=stride) {
                ++tried;
                SOCellPos cell{std::int16_t(start.x+unsigned(step)*x),
                               std::int16_t(start.z+unsigned(step)*z)};
                gpg::Vector3 q{cell.x+fp.mSizeX*.5f,0,cell.z+fp.mSizeZ*.5f};
                if (!allowed(cell,q)) continue;
                found=true;
                auto d=q-unit.GetPosition();
                float distance=d.x*d.x+d.y*d.y+d.z*d.z;
                if (distance<nearest) {
                    nearest=distance;
                    point=q;
                }
            }
        }
        if (found) return true;
    }
    return false;
}
} // namespace Moho

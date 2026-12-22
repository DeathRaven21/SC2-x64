#include "UserMeshSight.h"
#include "STIEntityVariable.h"
#include "UserResearch.h"
#include "GridLine.h"
#include <cmath>

namespace Moho {
namespace {
bool Covered(const CIntelGrid& grid,IntelCell cell) {                          // 0x67aa70
    return unsigned(cell.x)<unsigned(grid.Width()) && unsigned(cell.z)<unsigned(grid.Height()) &&
           grid.Cell(cell.x,cell.z)!=0;
}
std::shared_ptr<CIntelGrid> Vision(const UserArmy& army) {                     // 0xaa6480
    return army.mConstant.mGrids[0];
}
std::shared_ptr<CIntelGrid> WaterVision(const UserArmy& army) {                // 0xaa6460
    return army.mConstant.mGrids[1];
}
} // namespace

bool UserMeshSight::ShouldReleaseProp(const UserEntity& entity) const {
    auto* army=player.Army(focus);
    return !army || (unsigned(entity.mLayer)&6u) || VisibleAt(*army,entity.mPosition,1);
}

bool UserMeshSight::VisibleCell(const UserArmy& army,IntelCell cell,unsigned mask) const {
    const auto& grids=army.mConstant.mGrids;
    if (!grids[0] || !fogOfWar) return true;
    if ((mask&1) && Covered(*grids[0],cell)) return true;
    if ((mask&2) && grids[1] && Covered(*grids[1],cell)) return true;
    for (auto* ally:player.armies) {
        if (!ally || ally==&army || !ally->IsAlly(army.mConstant.mIndex)) continue;
        if (mask&1) {
            auto grid=Vision(*ally);
            if (!grid || Covered(*grid,cell)) return true;
        }
        if (mask&2) {
            auto grid=WaterVision(*ally);
            if (!grid || Covered(*grid,cell)) return true;
        }
    }
    return false;
}

bool UserMeshSight::VisibleAt(const UserArmy& army,gpg::Vector3 position,unsigned mask) const {
    const auto& grid=army.mConstant.mGrids[0];
    if (!grid || !fogOfWar) return true;
    // The client computes one cell from the vision step and reuses it for
    // water vision and allied grids, even when their dimensions differ.
    return VisibleCell(army,IntelCellAt(position,grid->Step()),mask);
}

bool UserMeshSight::VisibleCells(const UserArmy& army,gpg::Rect2i vision,gpg::Rect2i water,
                                  unsigned mask) const {
    auto covered=[&](const UserArmy& owner) {
        const auto& grids=owner.mConstant.mGrids;
        return ((mask&1) && (!grids[0] || grids[0]->CoversCells(vision))) ||
               ((mask&2) && (!grids[1] || grids[1]->CoversCells(water)));
    };
    if (covered(army)) return true;
    for (auto* ally:player.armies)
        if (ally && ally->IsAlly(army.mConstant.mIndex) && covered(*ally)) return true;
    return false;
}

bool UserMeshSight::VisibleArea(const UserArmy& army,gpg::Rect2f area) const {
    const auto& grids=army.mConstant.mGrids;
    if (!grids[0] || !grids[1] || !fogOfWar) return true;
    // Area tests rasterize the two grids independently. Allies use the
    // focused army's cell rectangles, including their clipped edge cells.
    auto cells=[&](int step) {
        const float scale=1.f/step;
        return gpg::Rect2i{FloorToInt(area.x0*scale),FloorToInt(area.y0*scale),
                           RoundToInt(std::ceil(area.x1*scale)),RoundToInt(std::ceil(area.y1*scale))};
    };
    return VisibleCells(army,cells(grids[0]->Step()),cells(grids[1]->Step()),3);
}

bool UserMeshSight::VisibleHeightArea(const UserArmy& army,gpg::Rect2i area) const {
    const auto& grids=army.mConstant.mGrids;
    if (!grids[0] || !grids[1] || !fogOfWar) return true;
    // Height patches truncate both ends independently on each grid.
    auto cells=[&](int step) {
        return gpg::Rect2i{area.x0/step,area.y0/step,area.x1/step,area.y1/step};
    };
    return VisibleCells(army,cells(grids[0]->Step()),cells(grids[1]->Step()),3);
}

bool UserMeshSight::Hidden(const UserEntity& entity,EVisibilityMode mode,bool shown) const {
    if (mode==VIZMODE_Never) return true;
    if (mode!=VIZMODE_Intel) return false;
    auto* army=player.Army(focus);
    if (!army) {
        for (auto* candidate:player.armies) {
            if (candidate && !candidate->mVariable.mUnknown160 &&
                candidate->mConstant.mIndex!=local && candidate->IsAlly(local)) {
                army=candidate;
                break;
            }
        }
    }
    if (!army) return false;
    const bool persistent=(entity.mId.value&0xf0000000u)==0x20000000u;
    if (persistent && shown) return false;
    unsigned mask=persistent ? 3u : (entity.mLayer&(LAYER_Sub|LAYER_Seabed)) ? 2u : 1u;
    return !VisibleAt(*army,entity.mPosition,mask);
}

void UserMeshSight::Update(bool& shown,const UserEntity& entity,
                           const SSTIEntityVariableData& data,bool hasModel) const {
    if (hasModel) shown=data.mUnknown119 && !Hidden(entity,data.mVisibility,shown);
}
} // namespace Moho

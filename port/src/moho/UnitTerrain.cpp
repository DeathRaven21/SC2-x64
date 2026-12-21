#include "UnitTerrain.h"
#include "AiAttacker.h"
#include "EntityRuntime.h"
#include "Sim.h"
#include "CommandGroups.h"
#include "NavigationAgent.h"
#include <stdexcept>
#include "STIMap.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"

namespace Moho {
void UpdateUnitTerrain(Unit& unit,const gpg::Vector3& pos) {
    auto* fp=unit.GetFootprint();
    if (!unit.mSim || !unit.mSim->mMap || !fp) return;
    const auto& map=*unit.mSim->mMap;
    auto cell=SOCellPos::FromCenter({pos.x,pos.z},fp->mSizeX,fp->mSizeZ);
    auto old=unit.mTerrainType;
    unit.mTerrainType=map.TerrainType(cell.x,cell.z);
    if (old==unit.mTerrainType) return;
    auto* last=map.TerrainDefinition(old);
    auto* next=map.TerrainDefinition(unit.mTerrainType);
    if (last && next) {
        std::vector<LuaObject> ignored;
        unit.Call("OnTerrainTypeChange",ignored,*next,*last);
    }
}

unsigned NavigationLayer(ELayer layer) {
    switch (layer) {
    case LAYER_Seabed: return 1;
    case LAYER_Sub: return 2;
    case LAYER_Air: return 4;
    default: return 0;
    }
}

void RefreshNavigationLayer(Unit& unit) {
    if (!unit.mNavigationAgent) return;
    if (!unit.mSim || !unit.mSim->mGroupPlanner)
        throw std::logic_error("navigation layer requires a group planner");
    unit.mSim->mGroupPlanner->ChangeAgentLayer(*unit.mNavigationAgent,
                                              NavigationLayer(unit.mVariable.mLayer));
}

void ChangeUnitLayer(Unit& unit,ELayer layer) {
    if (unit.mVariable.mLayer==layer) return;
    if (auto* attacker=unit.mAttacker) {
        for (unsigned i=0;i<attacker->WeaponCount();++i) {
            auto* weapon=attacker->WeaponAt(i);
            if (!weapon || !weapon->mBlueprint) continue;
            weapon->mFlags7C=weapon->mBlueprint->mFireTargetLayerCaps.Get(layer);
            if (weapon->mUnit) weapon->mUnit->mUnknown9B2=true;
        }
    }
    ChangeEntityLayer(unit,layer);
    if (unit.mNavigationAgent) RefreshNavigationLayer(unit);
}
} // namespace Moho

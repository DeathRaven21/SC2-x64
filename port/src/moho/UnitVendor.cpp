#include "AiAttacker.h"
#include "CommandInteract.h"
#include "CommandTaskActions.h"
#include "CostumeBlueprint.h"
#include "EntityFrameVector.h"
#include "GameRules.h"
#include "IssueImmediate.h"
#include "Unit.h"
#include "UnitCostumes.h"
#include "UnitWeapon.h"
#include "VendorBlueprint.h"
#include <set>
extern "C" {
#include <lua.h>
}

namespace Moho {
bool CommandTaskActions::ShowVendor(UnitVendor& vendor,CommandUnits&) {          // 0x7da840
    // Construct the two messages first, then queue the ID before the toggle.
    // Opening the scene never counts as a purchase for KillWhenUsed.
    STISceneRequest toggle(0,"vendor",true,nullptr);                            // 0x7dbfb0
    STISceneRequest select(1,"vendor",false,vendor.mBlueprint->mBlueprintId.c_str());
    auto& pending=vendor.mUnit->mSim->mSceneRequests;
    AppendFrameRecord(pending,select);                                         // 0x7dbf20
    AppendFrameRecord(pending,toggle);
    return false;
}

bool CommandTaskActions::VendCostumes(UnitVendor& vendor,CommandUnits& users,
                                      const std::vector<std::string>& items) { // 0x7da920
    auto& sim=*vendor.mUnit->mSim;
    auto* rules=sim.mRules;
    CommandUnits eligible;
    std::set<std::string> names;
    for (auto* entity:users.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        auto* costumes=unit->mCostumes;
        if (!costumes) continue;
        for (const auto& id:items) {
            auto* item=rules->FindVendorCostumeItem(RResId(id.c_str()));
            if (!item) continue;
            auto* set=rules->FindCostumeSet(RResId(item->mCostumeSet.c_str()));
            if (set && costumes->CanUse(*set)) {
                names.emplace(item->mCostumeSet.c_str());
                eligible.Insert(unit);
            }
        }
    }
    if (eligible.mMembers.empty()) return false;

    auto* L=sim.mLua;
    if (!L) throw std::logic_error("vendor costume order requires simulation Lua");
    lua_newtable(L);
    lua_newtable(L);
    int index=1;
    for (const auto& name:names) {
        lua_pushstring(L,name.c_str());
        lua_rawseti(L,-2,index++);
    }
    lua_setfield(L,-2,"CostumeSets");
    lua_pushliteral(L,"Dynamic");lua_setfield(L,-2,"Layer");
    lua_pushboolean(L,1);lua_setfield(L,-2,"ClearLayer");
    lua_pushboolean(L,1);lua_setfield(L,-2,"Apply");
    SUnitCommand order(UNITCOMMAND_SetCostume);
    order.mData=LuaObject(L,-1);
    lua_pop(L,1);

    // The filtered set chooses the simulation. At 0x7dae27 EDX still
    // points to the original users, including units without a costume.
    UNIT_IssueImmediateCommand(*eligible.mMembers[0]->mSim,order,users);
    return true;
}

bool CommandTaskActions::VendWeapons(UnitVendor& vendor,CommandUnits& users,
                                     const std::vector<std::string>& items) {  // 0x7daf40
    if (items.empty()) return false;
    auto* rules=vendor.mUnit->mSim->mRules;
    bool used=false;
    for (auto* entity:users.mMembers) {
        auto* attacker=static_cast<Unit*>(entity)->mAttacker;
        std::vector<UnitWeapon*> selected;
        for (const auto& id:items) {
            auto* item=rules->FindVendorWeaponItem(RResId(id.c_str()));
            if (item && attacker) {
                if (auto* weapon=attacker->WeaponByLabel(item->mWeaponLabel.c_str()))
                    selected.push_back(weapon);
            }
        }
        if (selected.empty()) continue;
        for (unsigned i=0;i<attacker->WeaponCount();++i) {
            auto* weapon=attacker->WeaponAt(i);
            if (weapon->mEnabled) weapon->SetEnabled(false);
        }
        // Every purchase fires the enable callback. Repeated labels count.
        for (auto* weapon:selected) weapon->SetEnabled(true);
        used=true;
    }
    return used;
}
} // namespace Moho

#include "AiConstructionUtility.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
std::string Text(const LuaObject& field) {
    auto arg=field.PushArgument();
    if (!arg.State()) throw LuaRuntimeError("missing building template value");
    auto* text=arg.ToString();
    std::string result=text ? text:"";
    lua_pop(arg.State(),1);
    if (!text) throw LuaRuntimeError("invalid building template value");
    return result;
}
void ReadMap(AiConstructionUtility::StringMap& map,const LuaObject& table) {
    for (LuaTableIterator it(table);it;++it) {
        auto key=Text(it.Key());
        map[key]=Text(it.Value());
    }
}
} // namespace

void AiConstructionUtility::Initialize() {
    if (mInitialized) return;
    auto* index=mSim && mSim->mRules ? mSim->mRules->Units():nullptr;
    if (!index || !mSim->mLua) throw std::logic_error("AI construction needs unit rules and a Lua state");
    // Snapshot before import. The import may itself change the rules.
    const auto units=*index;
    auto* state=mSim->mLua;
    auto ref=LuaImport(state,"/lua/AI/BuildingTemplates.lua");
    if (!ref.Push()) return;
    LuaObject module(state,-1);
    lua_pop(state,1);
    if (!LuaIsTable(module)) return;

    auto ids=LuaRawField(module,"BuildingIdToType");
    if (!LuaIsTable(ids)) return;
    ReadMap(mBuildingIdToType,ids);
    auto types=LuaRawField(module,"BuildingTypeToId");
    if (!LuaIsTable(types)) return; // The first map survives a failed second phase.
    // Faction numbering follows the VM's iteration order, ignoring the keys.
    for (LuaTableIterator it(types);it;++it) {
        StringMap faction;
        ReadMap(faction,it.Value());
        mBuildingTypeToId.push_back(std::move(faction));
    }
    for (auto& entry:units) {
        auto* bp=entry.second;
        if (!bp) continue;
        auto found=mBuildingIdToType.find(bp->mBlueprintId);
        if (found!=mBuildingIdToType.end()) mTemplates.emplace(found->second,bp);
    }
    mInitialized=true;
}

RUnitBlueprint* AiConstructionUtility::FindTemplate(const std::string& type) const {
    auto it=mTemplates.find(type);
    return it!=mTemplates.end() ? it->second:nullptr;
}

std::string AiConstructionUtility::BuildingId(const std::string& type,unsigned faction) const {
    // The x86 caller assumes a valid faction and dereferences null on a missing key.
    if (faction>=mBuildingTypeToId.size()) return {};
    const auto& table=mBuildingTypeToId[faction];
    auto it=table.find(type);
    return it!=table.end() ? it->second:std::string{};
}

unsigned AiConstructionUtility::FactionIndex(const Unit& unit) {
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) return 2;
    auto& id=bp->mBlueprintId;
    if (id.find("uu")!=std::string::npos) return 0;
    return id.find("uc")!=std::string::npos ? 1:2;
}
} // namespace Moho

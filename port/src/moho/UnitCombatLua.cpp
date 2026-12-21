#include "UnitCombatLua.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "LuaDiagnostic.h"
#include "ScriptObjectCast.h"
#include "Unit.h"
#include "UnitLifecycle.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int SetCreator(lua_State* L) {                                                // 0x7c02d0
    auto* unit=Unit::Require(L,1);
    unit->mRelatedUnit.Set(Unit::Require(L,2));
    unit->mUnknown9B2=true;
    return 0;
}

const char* ArmorKey(lua_State* L) {
    auto* name=LuaArgument(L,2).ToString();
    if (!name) throw LuaRuntimeError("Expected a damage type name");
    return name;
}

int AlterArmor(lua_State* L) {                                                // 0x7c0ba0
    auto* unit=Unit::Require(L,1);
    std::string key=ArmorKey(L);
    float multiplier=LuaArgument(L,3).ToNumber();
    unit->EnsureLifecycle().mArmor[key]=multiplier;
    return 0;
}

int GetArmorMult(lua_State* L) {                                              // 0x7c0d70
    auto* unit=Unit::Require(L,1);
    auto* key=ArmorKey(L);
    float multiplier=1;
    if (unit->mLifecycle) {
        const auto& armor=unit->mLifecycle->mArmor;
        auto it=armor.find(key);
        if (it!=armor.end()) multiplier=it->second;
    }
    lua_pushnumber(L,multiplier);
    return 1;
}

int ClearFocusEntity(lua_State* L) {                                          // 0x7c0f40
    Unit::Require(L,1)->SetBuildTarget(nullptr);
    return 0;
}

int SetFocusEntity(lua_State* L) {                                            // 0x7c10c0
    auto* unit=Unit::Require(L,1);
    unit->SetBuildTarget(RequireScriptObject<Entity>(L,2,true));
    return 0;
}

int TrackDamageToUnit(lua_State* L) {                                         // 0x7c2fe0
    auto* unit=Unit::Require(L,1);
    if (!lua_isnoneornil(L,2)) {
        auto* source=Entity::Require(L,2)->AsUnit();
        if (source) unit->RecordDamage(source,gpg::LoadX87(LuaArgument(L,3).ToNumber()));
    }
    return 0;
}

const LuaBinding methods[]={
    {"SetCreator","Set the creator for this unit",Invoke<SetCreator>},
    {"AlterArmor","Unit:AlterArmor(damageTypeName, multiplier)",Invoke<AlterArmor>},
    {"GetArmorMult","mult = Unit:GetArmorMult(damageTypeName)",Invoke<GetArmorMult>},
    {"ClearFocusEntity","ClearFocusEntity(self)",Invoke<ClearFocusEntity>},
    {"SetFocusEntity","SetFocusUnit(self, focus)",Invoke<SetFocusEntity>},
    {"TrackDamageToUnit","TrackDamageToUnit(self, damagingUnit, amount )",Invoke<TrackDamageToUnit>},
};
} // namespace

UnitCombatBindings::UnitCombatBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho

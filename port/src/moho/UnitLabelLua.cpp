#include "UnitLabelLua.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "LuaDiagnostic.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int GetUnitId(lua_State* L) {                                                 // 0x7c0180
    auto* blueprint=Unit::Require(L,1)->GetUnitBlueprint();
    if (!blueprint) throw LuaRuntimeError("Unit has no blueprint");
    lua_pushstring(L,blueprint->mBlueprintId.c_str());
    return 1;
}

template<unsigned slot> int Set(lua_State* L) {
    auto& text=Unit::Require(L,1)->mUnitVariable.mUnknown78[slot];
    const char* value=LuaArgument(L,2).ToString();
    if (!value) throw LuaRuntimeError("Unit label must be a string");
    text=value;                                                              // 0x794810, 0x7948b0
    return 0;
}

int GetDevText(lua_State* L) {                                                // 0x7d0c50
    const auto& text=Unit::Require(L,1)->mUnitVariable.mUnknown78[1];          // 0x794910
    if (text.empty()) lua_pushnil(L);
    else lua_pushstring(L,text.c_str());
    return 1;
}

const LuaBinding methods[]={
    {"GetUnitId","GetUnitId(self)",Invoke<GetUnitId>},
    {"SetCustomName","Unit:SetCustomName(name)",Invoke<Set<0>>},              // 0x7d0970
    {"SetDevText","Unit:SetDevText(name)",Invoke<Set<1>>},                    // 0x7d0ae0
    {"GetDevText","Unit:GetDevText()",Invoke<GetDevText>},
};
} // namespace

UnitLabelBindings::UnitLabelBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}
} // namespace Moho

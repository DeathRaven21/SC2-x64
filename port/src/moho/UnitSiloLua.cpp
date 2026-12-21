#include "UnitSiloLua.h"
#include "AiSiloBuild.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "LuaBindings.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

// Slot order is tactical, anti-nuke and nuke. The remove callbacks negate
// the argument before the same unchecked signed counter update.
template<int slot,bool remove>
int Change(lua_State* L) {                                                   // 0x7d2980..0x7d3360
    auto* unit=Unit::Require(L,1);
    if (auto* silo=dynamic_cast<CAiSiloBuildImpl*>(unit->mSiloBuild)) {
        int amount=LuaArgument(L,2).ToInteger();
        silo->ChangeAmmo(slot,remove ? int(0u-unsigned(amount)):amount);
    }
    return 0;
}

template<int slot>
int Count(lua_State* L) {                                                    // 0x7d2c40, 0x7d3080, 0x7d34c0
    auto* silo=Unit::Require(L,1)->mSiloBuild;
    lua_pushnumber(L,silo ? float(silo->Ammo(slot)):0.f);
    return 1;
}

int StopSiloBuild(lua_State* L) {                                              // 0x7c6bd0
    auto* unit=Unit::Require(L,1);
    if (auto* silo=dynamic_cast<CAiSiloBuildImpl*>(unit->mSiloBuild))
        silo->Cancel();
    return 0;
}

const LuaBinding methods[]={
    {"StopSiloBuild","StopSiloBuild(unit)",Invoke<StopSiloBuild>},
    {"GiveNukeSiloAmmo","Unit:GiveNukeSiloAmmo(num)",Invoke<Change<2,false>>},
    {"RemoveNukeSiloAmmo","Unit:RemoveNukeSiloAmmo(num)",Invoke<Change<2,true>>},
    {"GetNukeSiloAmmoCount","Unit:GetNukeSiloAmmoCount()",Invoke<Count<2>>},
    {"GiveTacticalSiloAmmo","Unit:GiveTacticalSiloAmmo(num)",Invoke<Change<0,false>>},
    {"RemoveTacticalSiloAmmo","Unit:RemoveTacticalSiloAmmo(num)",Invoke<Change<0,true>>},
    {"GetTacticalSiloAmmoCount","Unit:GetTacticalSiloAmmoCount()",Invoke<Count<0>>},
    {"GiveAntiNukeSiloAmmo","Unit:GiveAntiNukeSiloAmmo(num)",Invoke<Change<1,false>>},
    {"RemoveAntiNukeSiloAmmo","Unit:RemoveAntiNukeSiloAmmo(num)",Invoke<Change<1,true>>},
    {"GetAntiNukeSiloAmmoCount","Unit:GetAntiNukeSiloAmmoCount()",Invoke<Count<1>>},
};
} // namespace

UnitSiloBindings::UnitSiloBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Unit",&UnitMethods()));
}
} // namespace Moho

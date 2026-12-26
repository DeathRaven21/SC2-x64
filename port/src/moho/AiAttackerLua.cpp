#include "AiAttackerLua.h"
#include "AiAttackerImpl.h"
#include "AiTargetLua.h"
#include "AttackerTypes.h"
#include "LuaTable.h"
#include "LuaVectors.h"
#include "ScriptObjectCast.h"
#include "Unit.h"
#include "UnitGuard.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Attacker=CAiAttackerImpl;
template<int (*fn)(lua_State*,Attacker&)> int Invoke(lua_State* L) {
    try { return fn(L,*RequireScriptObject<Attacker>(L,1)); }                // 0x69d360
    catch (const std::exception& e) { lua_pushstring(L,e.what()); }
    return lua_error(L);
}

int GetUnit(lua_State* L,Attacker& a) {                                       // 0x6975c0
    a.Owner()->Table().PushArgument(L);
    return 1;
}
int AttackerWeaponsBusy(lua_State* L,Attacker& a) {                            // 0x697710
    lua_pushboolean(L,a.HasTarget());
    return 1;
}
int GetWeaponCount(lua_State* L,Attacker& a) {                                // 0x697860
    lua_pushnumber(L,float(a.WeaponCount()));
    return 1;
}
int SetDesiredTarget(lua_State* L,Attacker& a) {                               // 0x6979b0
    a.SetDesiredTarget(SCR_ReadAiTarget(L,2));
    return 0;
}
int GetDesiredTarget(lua_State* L,Attacker& a) {                               // 0x697b90
    return SCR_PushAiTarget(L,a.DesiredTarget());
}
int Stop(lua_State*,Attacker& a) { a.ClearTarget();return 0; }                // 0x697d30
int CanAttackTarget(lua_State* L,Attacker& a) {                                // 0x697e60
    lua_pushboolean(L,a.CanTarget(SCR_ReadAiTarget(L,2)));
    return 1;
}

// The original returns one result on a failed lookup without pushing a
// replacement. Lua then passes the topmost incoming argument back to the caller.
int FindBestEnemy(lua_State* L,Attacker& a) {                                  // 0x698060
    if (auto* primary=a.PrimaryWeapon()) {
        float radius=LuaArgument(L,2).ToNumber();
        auto& targets=a.Owner()->mGuardState->targets;
        if (auto* e=a.ChooseTarget(*primary,targets,radius,false)) e->Table().PushArgument(L);
    }
    return 1;
}
int GetTargetWeapon(lua_State* L,Attacker& a) {                                // 0x698220
    auto* w=a.SelectWeapon(*a.Owner(),SCR_ReadAiTarget(L,2));
    if (w) lua_pushnumber(L,float(w->mIndex));
    return 1;
}
int GetPrimaryWeapon(lua_State* L,Attacker& a) {                               // 0x698420
    if (auto* w=a.PrimaryWeapon()) lua_pushnumber(L,float(w->mIndex));
    return 1;
}
int GetMaxWeaponRange(lua_State* L,Attacker& a) {                              // 0x698580
    lua_pushnumber(L,a.TrackingRadius());
    return 1;
}
int IsWithinAttackRange(lua_State* L,Attacker& a) {                            // 0x6986d0
    bool indexed=lua_gettop(L)==3;
    auto* w=indexed ? a.WeaponAt(unsigned(LuaArgument(L,2).ToInteger())):nullptr;
    int index=indexed ? 3:2;
    LuaObject value(L,index);
    bool inRange;
    if (LuaIsNil(LuaRawField(value,"Type"))) {
        auto p=SCR_ReadVector3(value);
        inRange=indexed ? a.InRadius(w,p):a.InRadius(p);
    } else {
        auto target=SCR_ReadAiTarget(L,index);
        inRange=indexed ? a.InRange(w,target):a.InRange(target);
    }
    lua_pushboolean(L,inRange);
    return 1;
}
int IsTooClose(lua_State* L,Attacker& a) {                                     // 0x698ad0
    lua_pushboolean(L,a.TooClose(SCR_ReadAiTarget(L,2)));
    return 1;
}
int IsTargetExempt(lua_State* L,Attacker& a) {                                 // 0x698cd0
    lua_pushboolean(L,a.IsBeingReclaimedOrCaptured(Entity::Require(L,2)));
    return 1;
}
int HasSlavedTarget(lua_State* L,Attacker& a) {                                // 0x698ea0
    UnitWeapon* weapon=nullptr;
    if (auto* t=a.BodyTarget(weapon)) return SCR_PushAiTarget(L,*t);
    lua_pushnil(L);
    return 1;
}
int ResetReportingState(lua_State*,Attacker& a) { a.ResetEvent();return 0; } // 0x699060
int ForceEngage(lua_State* L,Attacker& a) {                                    // 0x699190
    a.AssignFocus(Entity::Require(L,2));
    return 0;
}
} // namespace

const std::array<LuaBinding,17> AiAttackerLuaBindings::entries{{
    {"GetUnit","Returns the unit this attacker is bound to.",Invoke<GetUnit>},
    {"AttackerWeaponsBusy","Returns if the attacker has any weapon that is currently attacking any enemies",Invoke<AttackerWeaponsBusy>},
    {"GetWeaponCount","Return the count of weapons",Invoke<GetWeaponCount>},
    {"SetDesiredTarget","Set the desired target",Invoke<SetDesiredTarget>},
    {"GetDesiredTarget","Get the desired target",Invoke<GetDesiredTarget>},
    {"Stop","Stop the attacker",Invoke<Stop>},
    {"CanAttackTarget","Loop through the weapons to see if the target can be attacked",Invoke<CanAttackTarget>},
    {"FindBestEnemy","Find the best enemy target for a weapon",Invoke<FindBestEnemy>},
    {"GetTargetWeapon","Loop through the weapons to find one that we can use to attack target",Invoke<GetTargetWeapon>},
    {"GetPrimaryWeapon","Loop through the weapons to find our primary weapon",Invoke<GetPrimaryWeapon>},
    {"GetMaxWeaponRange","Loop through the weapons to find the weapon with the longest range that is not manual fire",Invoke<GetMaxWeaponRange>},
    {"IsWithinAttackRange","Check if the target is within any weapon range",Invoke<IsWithinAttackRange>},
    {"IsTooClose","Check if the target is too close to our weapons",Invoke<IsTooClose>},
    {"IsTargetExempt","Check if the target is exempt from being attacked",Invoke<IsTargetExempt>},
    {"HasSlavedTarget","Check if the attack has a slaved weapon that currently has a target",Invoke<HasSlavedTarget>},
    {"ResetReportingState","Reset reporting state",Invoke<ResetReportingState>},
    {"ForceEngage","Force to engage enemy target",Invoke<ForceEngage>}
}};

AiAttackerLuaBindings::AiAttackerLuaBindings(LuaInitGroups& groups) {
    ATTACKER_RegisterTypes();
    Unit::RegisterReflection();
    static LuaMetatableFactory factory{LuaSaveSlot::Attacker};
    constexpr auto type="CAiAttackerImpl";
    mForms.push_back(std::make_unique<CScrLuaClassBinder>(groups.sim,"moho.CAiAttackerImpl_methods",factory,type));
    for (auto& entry:entries)
        mForms.push_back(std::make_unique<CScrLuaBinder>(groups.sim,entry,type,&factory));
}
} // namespace Moho

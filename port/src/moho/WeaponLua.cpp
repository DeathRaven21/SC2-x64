#include "WeaponLua.h"
#include "AiAttacker.h"
#include "AiReconDB.h"
#include "AniLua.h"
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "ProjectileBlueprint.h"
#include "STIMap.h"
#include "STISound.h"
#include "WeaponBlueprint.h"
#include <cstring>
#include "Projectile.h"
#include "ScriptAccess.h"
#include "Unit.h"
#include "UnitWeapon.h"

namespace Moho {
void ReadWeaponPriorities(lua_State* L,UnitWeapon& w) {
    w.mTargetPriorities.clear();
    for (int i=1;i<=int(lua_objlen(L,2));++i) {
        lua_rawgeti(L,2,i);
        LuaObject category(L,-1);
        lua_pop(L,1);
        w.mTargetPriorities.push_back(AsEntityCategory(category));
    }
}

namespace {
using ani_lua::Invoke;

template<int (*fn)(lua_State*,UnitWeapon&)>
int WeaponMethod(lua_State* L) { return fn(L,*RequireScriptObject<UnitWeapon>(L,1)); }

int Value(lua_State* L,const LuaObject& v) {
    if (!v.PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int SetWeaponBone(lua_State* L,UnitWeapon& w) {                             // 0x7e1ac0
    LuaArgument bone(L,2);
    if (w.mUnit && w.mUnit->mActor) w.mAimBone=LookupBone(*w.mUnit->mActor,bone);
    else w.mAimBone=bone.IsNumber() ? bone.ToInteger() : -1;
    return 0;
}
int PlaySound(lua_State* L,UnitWeapon& w) {                                 // 0x7e1c20
    const char* name=LuaArgument(L,2).ToString();
    auto* simulation=static_cast<Sim*>(LuaBindingContext(L)); // Lua VM context at 0xecd710
    if (!simulation) simulation=w.mSim;
    if (!name || !*name || !w.mUnit || !simulation) return 0;
    auto& sim=*simulation;
    auto index=sim.mFocusArmy;
    if (index!=~0u && !VisibleToArmy(*w.mUnit,index<sim.mArmies.size()?sim.mArmies[index]:nullptr)) return 0;
    STISoundRequest request(name);
    request.mKind=1;
    request.mPosition=w.AimPosition();
    AppendSoundRequest(sim.mSounds,request);
    return 0;
}
int SetEnabled(lua_State* L,UnitWeapon& w) {                                // 0x7e1e20
    w.SetEnabled(LuaArgument(L,2).ToBoolean());
    lua_settop(L,1);
    return 1;
}
int IsEnabled(lua_State* L,UnitWeapon& w) {                                 // 0x7e1fa0
    lua_pushboolean(L,w.mEnabled);
    return 1;
}
int SetTargetEntity(lua_State* L,UnitWeapon& w) {                           // 0x7e20f0
    auto* unit=Unit::Require(L,2);
    if (w.CanTarget(unit)) w.SetTarget(SCommandTarget(unit));
    return 0;
}
int SetTargetGround(lua_State* L,UnitWeapon& w) {                           // 0x7e2300
    SCommandTarget target(SCR_ReadVector3(LuaObject(L,2)));
    if (w.CanTarget(target)) w.SetTarget(target);
    return 0;
}
int ResetTarget(lua_State*,UnitWeapon& w) {                                 // 0x7e25a0
    w.SetTarget({});
    return 0;
}

int Launch(lua_State* L) {                                                    // 0x7e2730
    auto& weapon=*RequireScriptObject<UnitWeapon>(L,1);
    LuaArgument muzzle(L,2);
    int bone=-1;
    if (muzzle.IsNumber()) {
        bone=muzzle.ToInteger();
        // The original calls the owner query but ignores its return value.
        if (bone>=-2 && weapon.mUnit) (void)weapon.mUnit->IsDestroyed();
    } else if (weapon.mUnit && LuaStringCompatible(L,2)) {
        bone=weapon.mUnit->FindBone(muzzle.ToString());
    }
    auto* shot=weapon.CreateProjectileAtBone(bone);
    if (!shot) return 0;
    if (!shot->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int GetBlueprint(lua_State* L,UnitWeapon& w) {                              // 0x7e2940
    return Value(L,w.mBlueprint ? w.mBlueprint->GetLuaObject(L) : LuaObject{});
}
int GetProjectileBlueprint(lua_State* L,UnitWeapon& w) {                    // 0x7e2ad0
    return Value(L,w.mProjectile ? w.mProjectile->GetLuaObject(L) : LuaObject{});
}
int WeaponHasTarget(lua_State* L,UnitWeapon& w) {                           // 0x7e2c60
    lua_pushboolean(L,w.mTarget.mType!=STITARGET_None);
    return 1;
}
int Fire(lua_State* L) {                                                      // 0x7e2db0
    RequireScriptObject<UnitWeapon>(L,1)->Fire();
    return 0;
}
int SetFireControl(lua_State* L,UnitWeapon& w) {                            // 0x7e2ee0
    w.SetAimLabel(LuaArgument(L,2).ToString());
    return 1; // Returns the existing top argument, including any extra argument.
}
int IsFireControl(lua_State* L,UnitWeapon& w) {                             // 0x7e3040
    auto* label=LuaArgument(L,2).ToString();
    lua_pushboolean(L,label && std::strcmp(label,w.mAimLabel.c_str())==0);
    return 1;
}
int GetCurrentTarget(lua_State* L,UnitWeapon& w) {                          // 0x7e31e0
    auto* e=w.mTarget.mEntity.Get();
    return Value(L,e ? e->Table() : LuaObject{});
}
int TargetIsDesiredTarget(lua_State* L,UnitWeapon& w) {                     // 0x7e3340
    auto* attacker=w.mUnit ? w.mUnit->mAttacker:nullptr;
    lua_pushboolean(L,attacker && w.mTarget==attacker->DesiredTarget());
    return 1;
}
int GetCurrentTargetPos(lua_State* L,UnitWeapon& w) {                       // 0x7e35d0
    auto p=w.mTarget.Position(false);
    return Value(L,HasCoordinates(p) ? SCR_VectorObject(L,p) : LuaObject{});
}
int CanFire(lua_State* L,UnitWeapon& w) {                                   // 0x7e37a0
    const auto& target=w.mTarget;
    lua_pushboolean(L,target.IsValid() && w.CanFireAt(target) && w.HasAmmo() &&
                      w.RangeCheck(target.Position(true))==0);
    return 1;
}

template<float CWeaponAttributes::*field> int SetNumber(lua_State* L,UnitWeapon& w) {
    w.mAttributes.*field=LuaArgument(L,2).ToNumber();
    return 0;
}
template<float CWeaponAttributes::*field> int GetNumber(lua_State* L,UnitWeapon& w) {
    lua_pushnumber(L,w.mAttributes.*field);
    return 1;
}
int ChangeMinRadius(lua_State* L,UnitWeapon& w) {                           // 0x7e3c10
    w.mAttributes.SetMinRadius(LuaArgument(L,2).ToNumber());
    if (w.mUnit) w.mUnit->mUnknown9B2=true;
    return 0;
}
int ChangeMaxRadius(lua_State* L,UnitWeapon& w) {                           // 0x7e3d90
    w.mAttributes.SetMaxRadius(LuaArgument(L,2).ToNumber());
    if (w.mUnit) w.mUnit->mUnknown9B2=true;
    return 0;
}
int ChangeDamageType(lua_State* L,UnitWeapon& w) {                          // 0x7e4080
    const char* type=LuaArgument(L,2).ToString();
    if (type) w.mAttributes.SetDamageType(type);
    return 0;
}
int SetCenterOffset(lua_State* L,UnitWeapon& w) {                           // 0x7e4f40
    w.mAttributes.mOffset=SCR_ReadVector3(LuaObject(L,2));
    return 0;
}
int SetFireTargetLayerCaps(lua_State* L,UnitWeapon& w) {                    // 0x7e5110
    ELayer caps=LAYER_None;
    const char* name=LuaArgument(L,2).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&caps),name ? name : "");
    w.mFlags7C=unsigned(caps);
    if (w.mUnit) w.mUnit->mUnknown9B2=true;
    return 0;
}
int SetTargetingPriorities(lua_State* L,UnitWeapon& w) {                    // 0x7e5280
    if (!lua_istable(L,2)) return 0;
    ReadWeaponPriorities(L,w);
    return 0;
}
int ResetTargetingPriorities(lua_State*,UnitWeapon& w) {                    // 0x7e54c0
    w.ResetTargetPriorities();
    return 0;
}
int GetFiringRandomness(lua_State* L,UnitWeapon& w) {                       // 0x7e5660
    lua_pushnumber(L,w.mFiringRandomness);
    return 1;
}
int SetFiringRandomness(lua_State* L,UnitWeapon& w) {                       // 0x7e57a0
    w.mFiringRandomness=LuaArgument(L,2).ToNumber();
    return 0;
}
int GetFireClockPct(lua_State* L,UnitWeapon& w) {                           // 0x7e5910
    lua_pushnumber(L,w.ReloadProgress());
    return 1;
}
int ChangeProjectileBlueprint(lua_State* L,UnitWeapon& w) {                 // 0x7e5a80
    const char* name=LuaArgument(L,2).ToString();
    if (name) w.SetProjectile(name);
    return 0;
}
int TransferTarget(lua_State* L,UnitWeapon& w) {                            // 0x7e5c10
    RequireScriptObject<UnitWeapon>(L,2)->SetTarget(w.mTarget);
    return 0;
}
int BeenDestroyed(lua_State* L) {                                            // 0x7e5dd0
    lua_pushboolean(L,!RequireScriptObject<UnitWeapon>(L,1,true));
    return 1;
}

const LuaBinding entries[]{
    {"SetWeaponBone","UnitWeapon:SetWeaponBone(boneName)",Invoke<WeaponMethod<SetWeaponBone>>},
    {"PlaySound","UnitWeapon:PlaySound(weapon,eventName)",Invoke<WeaponMethod<PlaySound>>},
    {"SetEnabled","UnitWeapon:SetEnabled(enabled)",Invoke<WeaponMethod<SetEnabled>>},
    {"IsEnabled","UnitWeapon:IsEnabled()",Invoke<WeaponMethod<IsEnabled>>},
    {"SetTargetEntity","UnitWeapon:SetTarget(entity)",Invoke<WeaponMethod<SetTargetEntity>>},
    {"SetTargetGround","UnitWeapon:SetTarget(location)",Invoke<WeaponMethod<SetTargetGround>>},
    {"ResetTarget","UnitWeapon:ResetTarget()",Invoke<WeaponMethod<ResetTarget>>},
    {"CreateProjectile","UnitWeapon:CreateProjectile(muzzlebone)",Invoke<Launch>},
    {"GetBlueprint","blueprint = UnitWeapon:GetBlueprint()",Invoke<WeaponMethod<GetBlueprint>>},
    {"GetProjectileBlueprint","blueprint = UnitWeapon:GetProjectileBlueprint()",Invoke<WeaponMethod<GetProjectileBlueprint>>},
    {"WeaponHasTarget","bool = UnitWeapon:HasTarget()",Invoke<WeaponMethod<WeaponHasTarget>>},
    {"FireWeapon","bool = UnitWeapon:FireWeapon()",Invoke<Fire>},
    {"SetFireControl","UnitWeapon:SetFireControl(label)",Invoke<WeaponMethod<SetFireControl>>},
    {"IsFireControl","UnitWeapon:IsFireControl(label)",Invoke<WeaponMethod<IsFireControl>>},
    {"GetCurrentTarget","UnitWeapon:GetCurrentTarget()",Invoke<WeaponMethod<GetCurrentTarget>>},
    {"TargetIsDesiredTarget","UnitWeapon:TargetIsDesiredTarget()",Invoke<WeaponMethod<TargetIsDesiredTarget>>},
    {"GetCurrentTargetPos","UnitWeapon:GetCurrentTargetPos()",Invoke<WeaponMethod<GetCurrentTargetPos>>},
    {"CanFire","UnitWeapon:CanFire()",Invoke<WeaponMethod<CanFire>>},
    {"ChangeFiringTolerance","UnitWeapon:ChangeFiringTolerance(value)",Invoke<WeaponMethod<SetNumber<&CWeaponAttributes::mFiringTolerance>>>},
    {"ChangeRateOfFire","UnitWeapon:ChangeRateOfFire(value)",Invoke<WeaponMethod<SetNumber<&CWeaponAttributes::mRateOfFire>>>},
    {"ChangeMinRadius","UnitWeapon:ChangeMinRadius(value)",Invoke<WeaponMethod<ChangeMinRadius>>},
    {"ChangeMaxRadius","UnitWeapon:ChangeMaxRadius(value)",Invoke<WeaponMethod<ChangeMaxRadius>>},
    {"ChangeMaxHeightDiff","UnitWeapon:ChangeMaxHeightDiff(value)",Invoke<WeaponMethod<SetNumber<&CWeaponAttributes::mMaxHeightDiff>>>},
    {"ChangeDamageType","UnitWeapon:ChangeDamageType(typeName)",Invoke<WeaponMethod<ChangeDamageType>>},
    {"ChangeDamageRadius","UnitWeapon:ChangeDamageRadius(value)",Invoke<WeaponMethod<SetNumber<&CWeaponAttributes::mDamageRadius>>>},
    {"ChangeDamage","UnitWeapon:ChangeDamage(value)",Invoke<WeaponMethod<SetNumber<&CWeaponAttributes::mDamage>>>},
    {"GetDamage","UnitWeapon:GetDamage()",Invoke<WeaponMethod<GetNumber<&CWeaponAttributes::mDamage>>>},
    {"GetDamageRadius","UnitWeapon:GetDamageRadius()",Invoke<WeaponMethod<GetNumber<&CWeaponAttributes::mDamageRadius>>>},
    {"GetCriticalChance","UnitWeapon:GetCriticalChance()",Invoke<WeaponMethod<GetNumber<&CWeaponAttributes::mCriticalChance>>>},
    {"GetCriticalDamageMultiplier","UnitWeapon:GetCriticalDamageMultiplier()",Invoke<WeaponMethod<GetNumber<&CWeaponAttributes::mCriticalDamageMultiplier>>>},
    {"GetStunChance","UnitWeapon:GetStunChance()",Invoke<WeaponMethod<GetNumber<&CWeaponAttributes::mStunChance>>>},
    {"SetStunChance","UnitWeapon:SetStunChance()",Invoke<WeaponMethod<SetNumber<&CWeaponAttributes::mStunChance>>>},
    {"GetStunDuration","UnitWeapon:GetStunDuration()",Invoke<WeaponMethod<GetNumber<&CWeaponAttributes::mStunDuration>>>},
    {"SetStunDuration","UnitWeapon:SetStunDuration()",Invoke<WeaponMethod<SetNumber<&CWeaponAttributes::mStunDuration>>>},
    {"SetCenterOffset","UnitWeapon:SetCenterOffset()",Invoke<WeaponMethod<SetCenterOffset>>},
    {"SetFireTargetLayerCaps","UnitWeapon:SetFireTargetLayerCaps(mask)",Invoke<WeaponMethod<SetFireTargetLayerCaps>>},
    {"SetTargetingPriorities","Set the targeting priorities for this weapon",Invoke<WeaponMethod<SetTargetingPriorities>>},
    {"ResetTargetingPriorities","Reset the targeting priorities for this weapon to initial weapon blueprint values",Invoke<WeaponMethod<ResetTargetingPriorities>>},
    {"GetFiringRandomness","Get the firing randomness",Invoke<WeaponMethod<GetFiringRandomness>>},
    {"SetFiringRandomness","Set the firing randomness",Invoke<WeaponMethod<SetFiringRandomness>>},
    {"GetFireClockPct","Get the firing clock percent (0 - 1)",Invoke<WeaponMethod<GetFireClockPct>>},
    {"ChangeProjectileBlueprint","Change the projectile blueprint of a weapon",Invoke<WeaponMethod<ChangeProjectileBlueprint>>},
    {"TransferTarget","Transfer target from 1 weapon to another",Invoke<WeaponMethod<TransferTarget>>},
    {"BeenDestroyed","UnitWeapon:BeenDestroyed()",Invoke<BeenDestroyed>}
};
} // namespace

UnitWeaponLuaBindings::UnitWeaponLuaBindings(LuaInitGroups& groups,Sim* simulation)
    : mClass(groups.sim,"moho.weapon_methods",UnitWeaponMethods(),"UnitWeapon") { // 0x107c4e0
    UnitWeapon::RegisterReflection();
    SIM_RegisterEnums();
    auto& methods=UnitWeaponMethods();
    for (auto& entry:entries)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,entry,"UnitWeapon",&methods,simulation));
}
} // namespace Moho
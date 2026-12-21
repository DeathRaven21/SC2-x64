#include "AnimatorLua.h"
#include "AniLua.h"
#include "AniLuaInternal.h"
#include "AnimBlueprint.h"
#include "AnimationManipulator.h"
#include "GameRules.h"
#include "ResourceManager.h"
#include "ScaResource.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitReferences.h"

namespace Moho {
namespace {
using Player=CAnimationManipulator;
using ani_lua::Invoke;

int Create(lua_State* L) {                                                   // 0x718b10
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    auto player=std::make_unique<Player>(*unit,*unit->mActor,*unit->mSim);
    if (!player->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    player.release(); // The actor owns the new manipulator until Destroy.
    return 1;
}

template<bool raw> int Play(lua_State* L) {                                  // 0x718ca0, 0x718f50
    if (lua_isnoneornil(L,2)) return 0;
    auto& p=*ani_lua::Require<Player>(L);
    auto* name=LuaArgument(L,2).ToString();
    if (!name) return 0;
    auto* host=static_cast<ResourceFactoryHost*>(LuaBindingContext(L));
    if (!host) host=&ResourceManager::Get();
    const RRawAnimBlueprint* bp=nullptr;
    if constexpr (raw) {
        auto* rules=p.mSim ? p.mSim->mRules:nullptr;
        bp=rules ? rules->FindRawAnim(RResId(name)):nullptr;
        if (!bp) return 0;
    }
    auto clip=GetScaResource(*host,bp ? bp->mScaName.c_str():name);
    if (raw && !clip) return 0;
    p.Play(LuaArgument(L,3).ToBoolean(),LuaArgument(L,4).ToBoolean(),
           bp ? &bp->mEvents:nullptr,bp ? bp->mBlueprintId.c_str():nullptr,
           bp ? bp->mBlendInTime:-1.f,std::move(clip));
    lua_settop(L,1);
    return 1;
}

float Duration(const Player& p) { return p.mAnimation ? p.mAnimation->Header().duration:0.f; }

enum class Field { Rate,Fraction,Time,Normalized,Duration };

template<Field field> int Get(lua_State* L) {                                // 0x719270..0x719c70
    auto& p=*ani_lua::Require<Player>(L);
    if constexpr (field==Field::Rate) lua_pushnumber(L,p.mRate);
    if constexpr (field==Field::Time) lua_pushnumber(L,p.mTime);
    if constexpr (field==Field::Duration) lua_pushnumber(L,Duration(p));
    if constexpr (field==Field::Fraction) {
        auto duration=Duration(p);
        lua_pushnumber(L,duration>0 ? p.mTime/duration:0.f);
    }
    return 1;
}

template<Field field> int Set(lua_State* L) {                                // 0x7193b0..0x719ae0
    auto& p=*ani_lua::Require<Player>(L);
    float value=LuaArgument(L,2).ToNumber();
    if constexpr (field==Field::Rate) {
        p.SetRate(value);
        lua_settop(L,1);
    }
    if constexpr (field==Field::Fraction)
        p.SetFraction(value>1 ? 1.f:value>0 ? value:0.f);
    if constexpr (field==Field::Time) p.SetTime(value);
    if constexpr (field==Field::Normalized) p.SetTime(value*Duration(p));
    // Only SetRate returns self. The other setters leave the top argument.
    return 1;
}

void SetBone(Player& p,int bone,bool children,bool enabled) {                  // 0x719d50
    if (bone<0 || std::size_t(bone)>=p.mBoneMask.size()) return;
    p.SetBoneEnabled(bone,enabled);
    auto* skel=children && p.mController && p.mController->mPose ? p.mController->mPose->Skeleton():nullptr;
    if (skel)
        for (int child:skel->Children(bone)) SetBone(p,child,true,enabled);
}

int SetBoneEnabled(lua_State* L) {                                            // 0x719f00
    auto& p=*ani_lua::Require<Player>(L);
    // 0x719e30 tests 0x50e350 first. Numbers are converted to bone names too.
    auto* name=LuaArgument(L,2).ToString();
    int bone=p.mController && name ? LookupBone(*p.mController,name):-1;
    // The original branches around descendant traversal when arg 4 is true.
    SetBone(p,bone,!LuaArgument(L,4).ToBoolean(),LuaArgument(L,3).ToBoolean());
    lua_settop(L,1);
    return 1;
}

template<bool Player::*field> int Flag(lua_State* L) {                        // 0x71a0d0..0x71a350
    ani_lua::Require<Player>(L)->*field=LuaArgument(L,2).ToBoolean();
    return 0;
}

const LuaBinding methods[]{
    {"CreateAnimator","CreateAnimator(unit) -- create a manipulator for playing animations",Invoke<Create>},
    {"PlayAnim","AnimManipulator:PlayAnim(entity, animName, looping=false, scaleAnimBySpeed=false)",Invoke<Play<false>>},
    {"PlayAnimRaw","AnimManipulator:PlayAnimRaw(entity, animRaw, looping=false, scaleAnimBySpeed=false)",Invoke<Play<true>>},
    {"GetRate","rate = AnimationManipulator:GetRate()",Invoke<Get<Field::Rate>>},
    {"SetRate","AnimationManipulator:SetRate(rate)\nSet the relative rate at which this anim plays; 1.0 is normal speed.\nRate can be negative to play backwards or 0 to pause.",Invoke<Set<Field::Rate>>},
    {"GetAnimationFraction","fraction = AnimationManipulator:GetAnimationFraction()",Invoke<Get<Field::Fraction>>},
    {"SetAnimationFraction","AnimationManipulator:SetAnimationFraction(fraction)",Invoke<Set<Field::Fraction>>},
    {"GetAnimationTime","time = AnimationManipulator:GetAnimationTime()",Invoke<Get<Field::Time>>},
    {"SetAnimationTime","AnimationManipulator:SetAnimationTime(fraction)",Invoke<Set<Field::Time>>},
    {"SetNormalizedAnimationTime","AnimationManipulator:SetNormalizedAnimationTime(fraction)",Invoke<Set<Field::Normalized>>},
    {"GetAnimationDuration","duration = AnimationManipulator:GetAnimationDuration()",Invoke<Get<Field::Duration>>},
    {"SetBoneEnabled","AnimationManipulator:SetBoneEnabled(bone, value, include_decscendants=true)",Invoke<SetBoneEnabled>},
    {"SetOverwriteMode","AnimationManipulator:SetOverwriteMode(bool)",Invoke<Flag<&Player::mFlagCB>>},
    {"SetDisableOnSignal","AnimationManipulator:SetDisableOnSignal(bool)",Invoke<Flag<&Player::mFlagCC>>},
    {"SetDirectionalAnim","AnimationManipulator:SetDirectionalAnim(bool)",Invoke<Flag<&Player::mByDirection>>}
};
} // namespace

AnimatorLuaBindings::AnimatorLuaBindings(LuaInitGroups& groups,ResourceFactoryHost* resources) {
    Unit::RegisterReflection();
    UNIT_RegisterReferences();
    SCA_RegisterReflection();
    auto& sim=groups.sim;
    auto& factory=AnimationManipulatorMethods();
    constexpr auto type="CAnimationManipulator";
    mForms.push_back(std::make_unique<CScrLuaClassBinder>(sim,"moho.AnimationManipulator",factory,type));
    mForms.push_back(std::make_unique<CScrLuaBaseClassSpec>(sim,factory,AniManipulatorMethods(),type,
                                                           "derived from IAniManipulator"));
    for (auto& method:methods) {
        if (&method==methods) mForms.push_back(std::make_unique<CScrLuaBinder>(sim,method));
        else mForms.push_back(std::make_unique<CScrLuaBinder>(sim,method,type,&factory,resources));
    }
}
} // namespace Moho

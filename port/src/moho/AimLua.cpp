#include "AimLua.h"
#include "AimManipulator.h"
#include "AniLua.h"
#include "AniLuaInternal.h"
#include "LuaVectorMath.h"
#include "Unit.h"
#include <climits>

namespace Moho {
namespace {
using namespace ani_lua;

int Create(lua_State* L) {                                                    // 0x709060
    auto* weapon=Require<UnitWeapon>(L);
    const char* label=LuaArgument(L,2).ToString();
    if (!label || !weapon->mUnit || !weapon->mUnit->mActor || !weapon->mSim) return 0;
    auto& actor=*weapon->mUnit->mActor;
    lua_settop(L,5);
    int index[3];
    for (int i=0;i<3;++i) index[i]=LookupBone(actor,LuaArgument(L,3+i));
    weapon->mAimBone=index[2]>=0 ? index[2] : index[1]>=0 ? index[1] : index[0];
    auto aim=std::make_unique<CAimManipulator>(*weapon,*weapon->mSim,label,index[0],index[1],index[2]);
    if (!aim->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    aim.release(); // The actor owns the controller until Lua destroys it.
    return 1;
}

int SetArc(lua_State* L) {                                                    // 0x709260
    auto* a=Require<CAimManipulator>(L);
    float angles[6];
    for (int i=0;i<6;++i) angles[i]=LuaArgument(L,i+2).ToNumber()*draw::RadiansPerDegree;
    a->SetLimits(angles[0],angles[1],angles[2]*.1f,angles[3],angles[4],angles[5]*.1f);
    return 0;
}

template<int CAimManipulator::*timer> int SetTimer(lua_State* L) {              // 0x709430,0x7095a0
    auto* a=Require<CAimManipulator>(L);
    float n=LuaArgument(L,2).ToNumber()*10;
    a->*timer=n>=-0x1p31f && n<0x1p31f ? int(n):INT_MIN;
    return 0;
}
int OnTarget(lua_State* L) {                                                  // 0x709710
    lua_pushboolean(L,Require<CAimManipulator>(L)->mReady);
    return 1;
}
int Enable(lua_State* L) {                                                    // 0x709850
    auto* a=Require<CAimManipulator>(L);
    a->mAimEnabled=LuaArgument(L,2).ToBoolean();
    a->mReady=false;
    return 0;
}
int Freeze(lua_State* L) {                                                    // 0x709990
    auto* a=Require<CAimManipulator>(L);
    a->mFrozen=LuaArgument(L,2).ToBoolean();
    return 0;
}
int GetAngles(lua_State* L) {                                                 // 0x709ad0
    auto* a=Require<CAimManipulator>(L);
    lua_pushnumber(L,a->mYaw);
    lua_pushnumber(L,a->mPitch);
    return 2;
}
int SetAngles(lua_State* L) {                                                 // 0x709c30
    auto* a=Require<CAimManipulator>(L);
    float pitch=LuaArgument(L,3).ToNumber();
    a->SetAngles(LuaArgument(L,2).ToNumber(),pitch);
    return 0;
}
int Offset(lua_State* L) {                                                    // 0x709de0
    auto* a=Require<CAimManipulator>(L);
    a->SetHeadingOffset(LuaArgument(L,2).ToNumber());
    return 0;
}
} // namespace

const std::array<LuaBinding,10> AimLuaBindings::entries{{
    {"CreateAimController","CreateAimController(weapon, label, turretBone, [barrelBone], [muzzleBone])",Invoke<Create>},
    {"SetFiringArc","AimManipulator:SetFiringArc(minHeading, maxHeading, headingMaxSlew, minPitch, maxPitch, pitchMaxSlew)",Invoke<SetArc>},
    {"SetResetPoseTime","AimManipulator:SetResetPoseTime(resetTime)",Invoke<SetTimer<&CAimManipulator::mResetPoseTime>>},
    {"SetResetPoseTimer","AimManipulator:SetResetPoseTimer(resetTime)",Invoke<SetTimer<&CAimManipulator::mResetPoseTimer>>},
    {"OnTarget","AimManipulator:OnTarget()",Invoke<OnTarget>},
    {"SetEnabled","AimManipulator:SetEnabled(flag)",Invoke<Enable>},
    {"SetFrozen","AimManipulator:SetFrozen(flag)",Invoke<Freeze>},
    {"GetHeadingPitch","AimManipulator:GetHeadingPitch()",Invoke<GetAngles>},
    {"SetHeadingPitch","AimManipulator:SetHeadingPitch( heading, pitch )",Invoke<SetAngles>},
    {"SetAimHeadingOffset","AimManipulator:SetAimHeadingOffset( offset )",Invoke<Offset>}
}};

AimLuaBindings::AimLuaBindings(LuaInitGroups& groups) {
    CAimManipulator::RegisterTypes();
    auto& sim=groups.sim;
    auto& factory=AimMethods();
    constexpr auto type="CAimManipulator";
    mForms.push_back(std::make_unique<CScrLuaClassBinder>(sim,"moho.AimManipulator",factory,type));
    mForms.push_back(std::make_unique<CScrLuaBaseClassSpec>(sim,factory,AniManipulatorMethods(),type,
                                                          "derived from IAniManipulator"));
    mForms.push_back(std::make_unique<CScrLuaBinder>(sim,entries[0]));
    for (unsigned i=1;i<entries.size();++i)
        mForms.push_back(std::make_unique<CScrLuaBinder>(sim,entries[i],type,&factory));
}
} // namespace Moho

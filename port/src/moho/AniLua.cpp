#include "AniLua.h"
#include "BuilderArm.h"
#include "Sim.h"
#include "Unit.h"
#include "AniLuaInternal.h"

namespace Moho {
int LookupBone(const CAniActor& actor,const char* name) {
    auto* skel=actor.mPose ? actor.mPose->Skeleton() : nullptr;
    return skel ? skel->FindBone(name) : -1;
}
int LookupBone(const CAniActor& actor,LuaArgument arg) {
    if (arg.IsNumber()) return arg.ToInteger();
    const auto* name=arg.ToString();
    return name ? LookupBone(actor,name) : -1;
}

namespace {
using namespace ani_lua;

int CreateArm(lua_State* L) {                                                // 0x70dcc0
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    // The supplied help calls the last two arguments optional, but the
    // loop rejects -1 for any of the three slots, including nil arguments.
    lua_settop(L,4);
    int index[3];
    for (int i=0;i<3;++i) {
        index[i]=LookupBone(*unit->mActor,LuaArgument(L,2+i));
        if (index[i]==-1) return 0;
    }
    auto arm=std::make_unique<CBuilderArmManipulator>(*unit,*unit->mSim,index[0],index[1],index[2]);
    if (!arm->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    arm.release(); // Attached to the actor until Destroy or actor teardown.
    return 1;
}
int SetArc(lua_State* L) {                                                   // 0x70deb0
    auto* arm=Require<CBuilderArmManipulator>(L);
    float angles[6];
    for (int i=0;i<6;++i) angles[i]=LuaArgument(L,i+2).ToNumber()*.017453292f;
    arm->SetLimits(angles[0],angles[1],angles[2]*.1f,angles[3],angles[4],angles[5]*.1f);
    return 0;
}
int GetAngles(lua_State* L) {                                                // 0x70e080
    auto* arm=Require<CBuilderArmManipulator>(L);
    lua_pushnumber(L,arm->mYaw);
    lua_pushnumber(L,arm->mPitch);
    return 2;
}
int SetAngles(lua_State* L) {                                                // 0x70e1e0
    auto* arm=Require<CBuilderArmManipulator>(L);
    float pitch=LuaArgument(L,3).ToNumber();
    arm->SetAngles(LuaArgument(L,2).ToNumber(),pitch);
    return 0;
}
int Precedence(lua_State* L) {                                               // 0x713650
    auto* m=Require<IAniManipulator>(L);
    m->SetPriority(LuaArgument(L,2).ToInteger());
    lua_settop(L,1);
    return 1;
}
template<bool enable> int SetEnabled(lua_State* L) {                         // 0x713800, 0x713930
    Require<IAniManipulator>(L)->mEnabled=enable;
    return 0;
}
int Destroy(lua_State* L) {                                                  // 0x713a50
    delete Require<IAniManipulator>(L,true);
    return 0;
}
} // namespace

const std::array<LuaBinding,8> AniLuaBindings::entries{{
    {"CreateBuilderArmController","CreateBuilderArmController(unit,turretBone, [barrelBone], [aimBone])",Invoke<CreateArm>},
    {"SetAimingArc","BuilderArmManipulator:SetAimingArc(minHeading, maxHeading, headingMaxSlew, minPitch, maxPitch, pitchMaxSlew)",Invoke<SetArc>},
    {"GetHeadingPitch","CBuilderArmManipulator:GetHeading()",Invoke<GetAngles>},
    {"SetHeadingPitch","CBuilderArmManipulator:SetHeadingPitch( heading, pitch )",Invoke<SetAngles>},
    {"SetPrecedence","Manipulator:SetPrecedence(integer) -- change the precedence of this manipulator. Manipulators with higher precedence run first.",Invoke<Precedence>},
    {"Enable","Manipulator:Enable() -- enable a manipulator. Manipulators start out enabled so you only need this after calling Disable().",Invoke<SetEnabled<true>>},
    {"Disable","Manipulator:Disable() -- disable a manipulator. This immediately removes it from the bone computation, which may result in the bone's position snapping.",Invoke<SetEnabled<false>>},
    {"Destroy","Manipulator:Destroy() -- destroy a manipulator.",Invoke<Destroy>}
}};

AniLuaBindings::AniLuaBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    BUILDERARM_RegisterTypes();
    auto& arm=BuilderArmMethods();
    auto& manip=AniManipulatorMethods();
    auto& sim=groups.sim;
    constexpr auto armType="CBuilderArmManipulator";
    constexpr auto baseType="IAniManipulator";
    auto addArm=[&] {
        mForms.push_back(std::make_unique<CScrLuaClassBinder>(sim,"moho.BuilderArmManipulator",arm,armType));
        mForms.push_back(std::make_unique<CScrLuaBaseClassSpec>(sim,arm,manip,armType,"derived from IAniManipulator"));
    };
    // Nineteen translation units install the same class and base forms.
    // Applying them appends nineteen entries to the prototype's base list.
    for (int i=0;i<12;++i) addArm();                                         // 0x106c500 through 0x1075030
    mForms.push_back(std::make_unique<CScrLuaBinder>(sim,entries[0]));
    for (int i=1;i<=3;++i) mForms.push_back(std::make_unique<CScrLuaBinder>(sim,entries[i],armType,&arm));
    mForms.push_back(std::make_unique<CScrLuaClassBinder>(sim,"moho.manipulator_methods",manip,baseType));
    for (int i=4;i<=7;++i) mForms.push_back(std::make_unique<CScrLuaBinder>(sim,entries[i],baseType,&manip));
    for (int i=0;i<7;++i) addArm();                                          // 0x1079a40 through 0x10817c0
}
} // namespace Moho

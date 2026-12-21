#include "UnitSpawnLua.h"
#include "AniLua.h"
#include "AniLuaInternal.h"
#include "Camera.h"
#include "DrawMath.h"
#include "EntityBoneLua.h"
#include "EntityOrnament.h"
#include "GameRules.h"
#include "ResourceId.h"
#include "Sim.h"
#include "SimLuaContext.h"
#include "SimSpawn.h"
#include "SimulationEnums.h"
#include "Unit.h"
#include "UnitAttachment.h"
#include <cstring>

namespace Moho {
namespace {
int PushUnit(lua_State* L,Unit* unit) {
    if (!unit || !unit->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

template<bool hpr> int Create(lua_State* L) {                                 // 0x7d3640, 0x7d3bd0
    auto& sim=RequireLuaSimulation(L);
    LuaStack a(L);
    auto* name=a[1].ToString();
    if (!sim.mRules || !sim.mSpawn) throw LuaRuntimeError("No simulation spawn service");
    auto* bp=name ? sim.mRules->FindUnit(RResId(name)):nullptr;
    auto& army=RequireLuaArmy(sim,a[2]);
    if (!bp) { lua_pushnil(L); return 1; }
    VTransform pose;
    pose.position={a[3].ToNumber(),a[4].ToNumber(),a[5].ToNumber()};
    int layer=0;
    if constexpr (hpr) {
        pose.rotation=draw::RotationFromMatrix(OrnamentAxes(a[7].ToNumber(),a[6].ToNumber(),a[8].ToNumber()));
    } else {
        pose.rotation={a[9].ToNumber(),a[6].ToNumber(),a[7].ToNumber(),a[8].ToNumber()};
        const Quaternionf zero{};
        if (!std::memcmp(&pose.rotation,&zero,sizeof zero)) pose.rotation.w=1;
        if (lua_isstring(L,10)) layer=int(ParseLayer(a[10].ToString()));
    }
    constexpr int slot=hpr ? 9:11;
    auto args=lua_istable(L,slot) ? LuaObject(L,slot):LuaObject();
    auto* unit=sim.mSpawn->CreateUnit(SUnitCreationData(army,*bp,pose,layer,nullptr,true,args));
    return PushUnit(L,unit);
}

int CreateUnit2(lua_State* L) {                                              // 0x7d4120
    auto& sim=RequireLuaSimulation(L);
    LuaStack a(L);
    if (!sim.mRules || !sim.mSpawn) throw LuaRuntimeError("No simulation spawn service");
    const char* name=a[1].ToString();
    auto* bp=name ? sim.mRules->FindUnit(RResId(name)):nullptr;
    unsigned index=unsigned(a[2].ToInteger())-1;
    if (!bp || index>=sim.mArmies.size() || !sim.mArmies[index]) return PushUnit(L,nullptr);
    const char* layer=a[3].ToString();
    int mode=layer ? int(ParseLayer(layer)):0;
    float z=a[5].ToNumber(),x=a[4].ToNumber();
    float angle=a[6].ToNumber()*.008726646192371845f;
    float s=float(draw::Sine(angle)),c=float(draw::Cosine(angle));
    VTransform pose{{c,s*0.f,s,s*0.f},{x,0,z}};
    SUnitCreationData data(*sim.mArmies[index],*bp,pose,mode);
    // This entry point writes the pose flag only, even with a nonzero layer.
    data.mFlag25=false;
    return PushUnit(L,sim.mSpawn->CreateUnit(data));
}

template<bool attached>
int CreateChild(lua_State* L) {                                              // 0x7d4480, 0x7d4810
    auto& sim=RequireLuaSimulation(L);
    LuaStack a(L);
    if (!sim.mRules || !sim.mSpawn) throw LuaRuntimeError("No simulation spawn service");
    auto* name=a[1].ToString();
    auto& army=RequireLuaArmy(sim,a[2]);
    auto& parent=*Unit::Require(L,3);
    auto* bp=name ? sim.mRules->FindUnit(RResId(name)):nullptr;
    if (!bp) return PushUnit(L,nullptr);
    VTransform pose;
    if constexpr (attached) {
        pose=parent.GetTransform();
    } else {
        int bone=LuaBoneIndex(parent,a[4]);
        if (bone>=0) parent.BoneCount();
        pose=parent.WorldPose(bone);
    }
    SUnitCreationData data(army,*bp,pose);
    if constexpr (!attached) data.mFlag25=true;
    auto* unit=sim.mSpawn->CreateUnit(data);
    if constexpr (attached) {
        if (!unit || !parent.mActor || !unit->mActor) return PushUnit(L,nullptr);
        int childBone=LookupBone(*unit->mActor,a[4]);
        int parentBone=LookupBone(*parent.mActor,a[5]);
        AttachUnit(*unit,parent,parentBone,childBone,{{1,0,0,0},{}});
    }
    return PushUnit(L,unit);
}

const LuaBinding globals[]={
    {"CreateUnit","blueprint, army, tx, ty, tz, qx, qy, qz, qw, [layer], [createargs]",ani_lua::Invoke<Create<false>>},
    {"CreateUnitHPR","blueprint, army, x, y, z, pitch, yaw, roll, [createargs]",ani_lua::Invoke<Create<true>>},
    {"CreateUnit2","blueprint, army, layer, x, z, heading",ani_lua::Invoke<CreateUnit2>},
    {"CreateUnitAtBone","blueprint, army, parent, attachToBone",ani_lua::Invoke<CreateChild<false>>},
    {"CreateAttachedUnit","blueprint, army, parent, attachBone, attachToBone",ani_lua::Invoke<CreateChild<true>>},
};
} // namespace

UnitSpawnLuaBindings::UnitSpawnLuaBindings(LuaInitGroups& groups,Sim* sim) {
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho

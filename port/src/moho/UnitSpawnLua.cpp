#include "UnitSpawnLua.h"
#include "AniLuaInternal.h"
#include "Camera.h"
#include "EntityOrnament.h"
#include "GameRules.h"
#include "ResourceId.h"
#include "Sim.h"
#include "SimLuaContext.h"
#include "SimSpawn.h"
#include "SimulationEnums.h"
#include "Unit.h"
#include <cstring>

namespace Moho {
namespace {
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
    if (!unit || !unit->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}
const LuaBinding globals[]={
    {"CreateUnit","blueprint, army, tx, ty, tz, qx, qy, qz, qw, [layer], [createargs]",ani_lua::Invoke<Create<false>>},
    {"CreateUnitHPR","blueprint, army, x, y, z, pitch, yaw, roll, [createargs]",ani_lua::Invoke<Create<true>>},
};
} // namespace

UnitSpawnLuaBindings::UnitSpawnLuaBindings(LuaInitGroups& groups,Sim* sim) {
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho

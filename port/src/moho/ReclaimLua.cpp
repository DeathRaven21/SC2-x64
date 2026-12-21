#include "ReclaimLua.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "LuaVectors.h"
#include "Prop.h"
#include "PropCreate.h"
#include "SimLuaContext.h"
#include "SimulationEnums.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

template<unsigned index>
int GetActualCost(lua_State* L) {
    // These values include the modifiers applied by the builder at creation.
    lua_pushnumber(L,Unit::Require(L,1)->mUnitConstant.mValues[index]);
    return 1;
}

int GetCurrentLayer(lua_State* L) {                                           // 0x7cdaf0
    lua_pushstring(L,LayerName(Unit::Require(L,1)->mVariable.mLayer));
    return 1;
}

int CreatePropResource(lua_State* L) {                                        // 0x809b00
    auto& sim=RequireLuaSimulation(L);
    auto* army=FindLuaArmy(sim,{L,1});
    VTransform pose{{1,0,0,0},SCR_ReadVector3(LuaObject(L,2))};
    auto* prop=CreateProp(sim,LuaArgument(L,3).ToString(),pose,1.f,true,army);
    // 0x809c8c assumes all referenced blueprints have been loaded.
    if (!prop) {
        lua_pushnil(L);
        return 1;
    }
    prop->mReclaimMass=LuaArgument(L,4).ToNumber();
    prop->mReclaimEnergy=LuaArgument(L,5).ToNumber();
    prop->mReclaimTime=LuaArgument(L,6).ToNumber();
    if (!prop->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

const LuaBinding methods[]={
    {"GetActualBuildTime","unit:GetActualBuildTime()",Invoke<GetActualCost<0>>},    // 0x7d7460
    {"GetActualBuildMass","unit:GetActualBuildMass()",Invoke<GetActualCost<1>>},    // 0x7d75a0
    {"GetActualBuildEnergy","unit:GetActualBuildEnergy()",Invoke<GetActualCost<2>>},// 0x7d76e0
    {"GetCurrentLayer","GetUnitId(self)",Invoke<GetCurrentLayer>},
};
const LuaBinding resource{"CreatePropResource",
    "CreatePropResource(army, location, prop_blueprint_id, mass ,energy, time)",
    Invoke<CreatePropResource>};
} // namespace

ReclaimLuaBindings::ReclaimLuaBindings(LuaInitGroups& groups,Sim* sim) {
    Unit::RegisterReflection();
    Prop::RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,resource,"<global>",nullptr,sim));
}
} // namespace Moho

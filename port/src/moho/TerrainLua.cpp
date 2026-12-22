#include "TerrainLua.h"
#include "TerrainEdit.h"
#include "AniLuaInternal.h"
#include "LuaTable.h"
#include "LuaVectors.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimLuaContext.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

const STIMap& Map(lua_State* L) {
    auto* map=RequireLuaSimulation(L).mMap;
    if (!map) throw LuaRuntimeError("Simulation has no map");
    return *map;
}

int Flatten(lua_State* L) {                                                  // 0x893450
    auto& sim=RequireLuaSimulation(L);
    int x=LuaArgument(L,1).ToInteger();
    int z=LuaArgument(L,2).ToInteger();
    int right=int(unsigned(x)+unsigned(LuaArgument(L,3).ToInteger()));
    int bottom=int(unsigned(z)+unsigned(LuaArgument(L,4).ToInteger()));
    FlattenMapRect(sim,{x,z,right,bottom},LuaArgument(L,5).ToNumber());
    return 0;
}

int GetMapSize(lua_State* L) {                                                // 0x8964f0
    auto& map=Map(L);
    lua_pushnumber(L,float(map.Width()));
    lua_pushnumber(L,float(map.Height()));
    return 2;
}

template<bool surface>
int GetHeight(lua_State* L) {
    auto& map=Map(L);
    float x=LuaArgument(L,1).ToNumber();
    float z=LuaArgument(L,2).ToNumber();
    lua_pushnumber(L,surface ? map.SurfaceHeight(x,z):float(map.TerrainHeight(x,z)));
    return 1;
}

int WaterHeight(lua_State* L) {                                                // 0x8967c0, 0x896880
    lua_pushnumber(L,Map(L).WaterElevation());
    return 1;
}

const LuaObject* TerrainAt(lua_State* L) {                                    // 0x892bb0
    auto& map=Map(L);
    int x=LuaArgument(L,1).ToInteger(),z=LuaArgument(L,2).ToInteger();
    return map.TerrainDefinition(map.TerrainType(x,z));
}

int GetTerrainType(lua_State* L) {                                            // 0x896a60
    auto* type=TerrainAt(L);
    if (!type || !type->PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

float TypeOffset(const LuaObject* type) {                                     // 0x892c50
    if (!type || !LuaIsTable(*type)) return 0;
    auto field=LuaRawField(*type,"HeightOffset");
    if (!field.Push()) return 0;
    auto* state=field.State();
    float offset=LuaArgument(state,-1).ToNumber();
    lua_pop(state,1);
    return offset;
}

int GetTerrainTypeOffset(lua_State* L) {                                      // 0x896940
    lua_pushnumber(L,TypeOffset(TerrainAt(L)));
    return 1;
}

std::uint8_t TypeCode(lua_State* L,int arg) {
    if (!lua_istable(L,arg)) throw LuaRuntimeError("Expected a terrain type table");
    lua_pushliteral(L,"TypeCode");
    lua_rawget(L,arg);
    auto code=std::uint8_t(LuaArgument(L,-1).ToInteger());
    lua_pop(L,1);
    return code;
}

int CellIndex(float value) {
    // 0x896c68 converts via a signed 64-bit x87 temporary and uses its low 32 bits.
    return value>=-0x1p63f && value<0x1p63f ? int(std::uint32_t(std::int64_t(value))) : 0;
}

int SetTerrainType(lua_State* L) {                                           // 0x896c00
    auto& map=Map(L);
    int x=CellIndex(LuaArgument(L,1).ToNumber());
    int z=CellIndex(LuaArgument(L,2).ToNumber());
    map.SetTerrainType(x,z,TypeCode(L,3));
    return 0;
}

int SetTerrainTypeRect(lua_State* L) {                                       // 0x896dc0
    auto& map=Map(L);
    auto rect=SCR_ReadRectInt(LuaObject(L,1));
    map.SetTerrainTypeRect(rect,TypeCode(L,2));
    return 0;
}

const LuaBinding globals[]={
    {"FlattenMapRect","FlattenRect(x, z, sizex, sizez, elevation)",Invoke<Flatten>}, // 0x8933f0
    {"GetMapSize","sizeX, sizeZ = GetMapSize()",Invoke<GetMapSize>},
    {"GetTerrainHeight","type = GetTerrainHeight(x,z)",Invoke<GetHeight<false>>},  // 0x8965c0
    {"GetSurfaceHeight","type = GetSurfaceHeight(x,z)",Invoke<GetHeight<true>>},   // 0x8966e0
    {"GetWaterHeight","type = GetWaterHeight()",Invoke<WaterHeight>},
    {"GetTerrainTypeOffset","type = GetTerrainTypeOffset(x,z)",Invoke<GetTerrainTypeOffset>},
    {"GetTerrainType","type = GetTerrainType(x,z)",Invoke<GetTerrainType>},
    {"SetTerrainType","SetTerrainType(x,z,type)",Invoke<SetTerrainType>},
    {"SetTerrainTypeRect","SetTerrainType(rect,type)",Invoke<SetTerrainTypeRect>},
};
} // namespace

TerrainLuaBindings::TerrainLuaBindings(LuaInitGroups& groups,Sim* sim) {
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho

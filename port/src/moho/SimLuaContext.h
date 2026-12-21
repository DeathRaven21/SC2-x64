#pragma once
struct lua_State;

namespace Moho {
class LuaArgument;
class Sim;
class SimArmy;

// A standalone host can supply a borrowed Sim through CScrLuaBinder.
// SimBoot records the game in the Lua registry instead.
Sim* FindLuaSimulation(lua_State*);
Sim& RequireLuaSimulation(lua_State*);
SimArmy* FindLuaArmy(Sim&,LuaArgument);                                      // 0x81df70
SimArmy& RequireLuaArmy(Sim&,LuaArgument);
unsigned LuaEffectArmy(Sim&,LuaArgument);                                     // 0x81e130
} // namespace Moho

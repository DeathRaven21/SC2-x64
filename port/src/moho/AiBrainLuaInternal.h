#pragma once
#include "AiBrainLua.h"
#include "Sim.h"
#include "SimArmy.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ai_lua {
extern const LuaBinding economyChanges[5],economyQueries[7];
extern const LuaBinding listUnits[1],unitQueries[3],startPosition[1],noRush[1];
extern const LuaBinding platoonQueries[4],platoonLifecycle[3],platoonUnits[2];
extern const LuaBinding strategyCreate[1];
extern const LuaBinding strategyCompleted[1],strategyVeterancy[1],strategyStartingBase[1];
extern const LuaBinding strategySettings[5],strategyBases[2],strategyConditions[1],strategyEvents[1],strategyResources[3];
extern const LuaBinding neuralMethods[2];
extern const LuaBinding threatQueries[6];
extern const LuaBinding areaQueries[2],attackQueries[3],pickAttack[1];
extern const LuaBinding productionQueries[2],researchMethods[5];
extern const LuaBinding creationQueries[2],buildStructure[1],buildUnit[1];
extern const LuaBinding decideBuild[1],placementQuery[1],builderQueries[2],engineerQuery[1];

inline SimArmy& Army(CAiBrain& brain) {
    if (!brain.mArmy) throw LuaRuntimeError("AI brain has no army");
    return *brain.mArmy;
}
inline const char* String(lua_State* L,int index) {
    auto* text=LuaArgument(L,index).ToString();
    if (!text) throw LuaRuntimeError("expected string");
    return text;
}
inline void Push(lua_State* L,const LuaObject& object) {
    if (!object.PushArgument(L).State()) lua_pushnil(L);
}
inline void Push(lua_State* L,const CScriptObject* object) {
    if (object) Push(L,object->Table());
    else lua_pushnil(L);
}
template<auto Callback> int Method(lua_State* L) {
    try {
        auto* host=static_cast<AiBrainLuaHost*>(LuaBindingContext(L));
        if (!host) throw LuaRuntimeError("AI brain method has no simulation host");
        return Callback(L,*CAiBrain::Require(L,1),*host);
    } catch (const std::exception& e) { lua_pushstring(L,e.what()); }
    catch (...) { lua_pushliteral(L,"AI brain callback failed"); }
    return lua_error(L);
}
} // namespace Moho::ai_lua

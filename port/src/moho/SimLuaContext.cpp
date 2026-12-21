#include "SimLuaContext.h"
#include "LuaBindings.h"
#include "SimArmy.h"
#include "SimBoot.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
Sim* FindLuaSimulation(lua_State* L) {
    auto* sim=static_cast<Sim*>(LuaBindingContext(L));
    return sim ? sim:SIM_FromLua(L);
}

Sim& RequireLuaSimulation(lua_State* L) {
    auto* sim=FindLuaSimulation(L);
    if (!sim) throw LuaRuntimeError("No simulation in this Lua state");
    return *sim;
}

SimArmy* FindLuaArmy(Sim& sim,LuaArgument arg) {                                     // 0x81df70
    if (arg.IsNumber()) {
        unsigned i=unsigned(arg.ToInteger())-1;
        if (i<sim.mArmies.size() && sim.mArmies[i]) return sim.mArmies[i];
    } else if (arg.Type()==LUA_TSTRING) {
        const char* name=arg.ToString();
        for (auto* army:sim.mArmies)                                          // 0x821520, 0x8215e0
            if (army && army->mConstant.mArmyName==name) return army;
    }
    return nullptr;
}

SimArmy& RequireLuaArmy(Sim& sim,LuaArgument arg) {
    if (auto* army=FindLuaArmy(sim,arg)) return *army;
    throw LuaRuntimeError("Invalid army identifier");
}

unsigned LuaEffectArmy(Sim& sim,LuaArgument arg) {                                 // 0x81e130
    if (arg.IsNumber()) {
        int i=arg.ToInteger();
        return i>0 ? unsigned(i-1):~0u;
    }
    if (arg.Type()==LUA_TSTRING) {
        if (auto* army=FindLuaArmy(sim,arg)) return army->mConstant.mIndex;
    }
    return ~0u;
}
} // namespace Moho

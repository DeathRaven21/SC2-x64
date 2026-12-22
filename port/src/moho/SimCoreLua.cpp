#include "SimCoreLua.h"
#include "AniLuaInternal.h"
#include "CommandDecoder.h"
#include "EntityDB.h"
#include "LuaLog.h"
#include "Sim.h"
#include "SimConsole.h"
#include "SimLuaContext.h"
#include "SimulationControl.h"
#include "Unit.h"
#include <cstdlib>

namespace Moho {
namespace {
using ani_lua::Invoke;

void PrintLine(lua_State* L,const char* text) {                              // 0x87eef0
    SIM_Message(RequireLuaSimulation(L),"%s",text);
}
int Print(lua_State* L) {                                                    // 0x87ef20
    return LuaPrintLines(L,PrintLine);
}
int CheatsEnabled(lua_State* L) {                                            // 0x87efe0, 0x87f090
    lua_pushboolean(L,SIM_CheckCheats(RequireLuaSimulation(L)));
    return 1;
}
int CurrentSource(lua_State* L) {                                           // 0x87f140
    auto& sim=RequireLuaSimulation(L);
    auto sender=sim.mConsole.mSender;
    // The sender selects a slot. The stored command source id may differ.
    if (sender==0xff || !sim.mControl || sender>=sim.mControl->players.size())
        lua_pushnil(L);
    else lua_pushnumber(L,float(int(sim.mControl->players[sender].id+1)));
    return 1;
}
int Pause(lua_State* L) {                                                   // 0x87f250
    SimulationCommandSink(RequireLuaSimulation(L)).Pause();
    return 0;
}
int Resume(lua_State* L) {                                                  // 0x87f2f0
    SimulationCommandSink(RequireLuaSimulation(L)).Resume();
    return 0;
}
int GameOver(lua_State* L) {                                                // 0x87f400
    const auto& sim=RequireLuaSimulation(L);
    lua_pushboolean(L,sim.mOthersEjected || sim.mStopped);
    return 1;
}

template<bool unit>
int ById(lua_State* L) {                                                    // 0x87f4c0, 0x87f5c0
    auto* db=RequireLuaSimulation(L).mEntities;
    // The executable converts even numeric arguments to text before
    // reading their signed decimal prefix.
    auto* text=LuaArgument(L,1).ToString();
    Entity* entity=db && text ? db->Find({unsigned(std::atoi(text))}):nullptr;
    if (unit && entity) entity=entity->AsUnit();
    if (!entity || !entity->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int DebugGetSelection(lua_State* L) {                                        // 0x899100
    auto& sim=RequireLuaSimulation(L);
    const auto selected=SIM_Control(sim).mSelection;                          // 0x89d900
    auto* db=sim.mEntities;
    lua_newtable(L);
    int index=1;
    for (auto id=selected.GetNext(~0u);id!=selected.Max();id=selected.GetNext(id)) {
        auto* entity=db ? db->Find({id}):nullptr;
        auto* unit=entity ? entity->AsUnit():nullptr;
        if (!unit) continue;
        if (!unit->GetLuaObject().PushArgument(L).IsPresent()) lua_pushnil(L);
        lua_rawseti(L,-2,index++);
    }
    return 1;
}

const LuaBinding globals[]={
    {"print","Print a log message",Invoke<Print>},
    {"CheatsEnabled","Return true if cheats are enabled.  Logs the cheat attempt no matter what.",
        Invoke<CheatsEnabled>},
    {"GetCurrentCommandSource","Return the (1 based) index of the current command source.",Invoke<CurrentSource>},
    {"SimRequestPause","Pause the world simulation.",Invoke<Pause>},
    {"SimResume","Resume the world simulation.",Invoke<Resume>},
    {"IsGameOver","Return true if the game is over (i.e. EndGame() has been called).",Invoke<GameOver>},
    {"GetEntityById","Get entity by entity id",Invoke<ById<false>>},
    {"GetUnitById","Get entity by entity id",Invoke<ById<true>>},
    {"DebugGetSelection","Get DEBUG info for UI selection",Invoke<DebugGetSelection>},
};
} // namespace

SimCoreLuaBindings::SimCoreLuaBindings(LuaInitGroups& groups,Sim* sim) {
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho

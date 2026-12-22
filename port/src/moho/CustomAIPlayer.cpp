#include "CustomAIPlayer.h"
#include "GameSessionManager.h"
#include "DoScript.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho::UICustomAI {
unsigned NextPlayerIndex(const GSMGameData& game) {
    for (unsigned i=100;i<99999;++i) {
        bool found=false;
        for (const auto& entry:game.mPlayers) {
            if (entry.second.mUnknown10==i) { found=true;break; }
        }
        if (!found) return i;
    }
    return 0;
}

LuaObject ReadFactionColors(lua_State* state,int faction,const ScriptReader& reader) {
    if (!state || faction>=3) return {};
    lua_newtable(state);
    LuaReference env(state,-1);
    LuaObject table(state,-1);
    lua_pop(state,1);
    const char* path="/lua/common/GameColors.lua";
    if (!(reader?reader(state,path,&env):DoScript(state,path,&env))) return {};
    auto factions=LuaRawField(LuaRawField(table,"GameColors"),"FactionColors");
    if (!LuaIsTable(factions)) return {};
    factions.Push();
    lua_rawgeti(state,-1,faction+1);
    LuaObject choices(state,-1);
    lua_pop(state,2);
    return choices;
}

int FactionColors(lua_State* state,int faction,const ScriptReader& reader) {
    auto choices=ReadFactionColors(state,faction,reader);
    if (!LuaIsTable(choices)) return 0;
    int count=0;
    for (LuaTableIterator it(choices);it;++it) ++count;
    return count;
}

int NextColor(const GameSessionManager& session,lua_State* state,int faction,
              const ScriptReader& reader) {
    GSMGameData game;
    session.ReadGame(game);
    const int count=FactionColors(state,faction,reader);
    int color=0;
    for (;color<=count;++color) {
        bool available=true;
        for (const auto& entry:game.mPlayers) {
            const auto& player=entry.second;
            if (player.mUnknown1C==color && !player.mUnknown2B) available=false;
        }
        if (available) break;
    }
    return color;
}
} // namespace Moho::UICustomAI
#pragma once
#include <functional>
struct lua_State;
struct GSMGameData;
class GameSessionManager;

namespace Moho {
class LuaReference;
class LuaObject;
namespace UICustomAI {
using ScriptReader=std::function<bool(lua_State*,const char*,const LuaReference*)>;
unsigned NextPlayerIndex(const GSMGameData&);                                  // 0xc78720
LuaObject ReadFactionColors(lua_State*,int faction,const ScriptReader& reader={});
int FactionColors(lua_State*,int faction,const ScriptReader& reader={});        // 0xc7a100
int NextColor(const GameSessionManager&,lua_State*,int faction,
              const ScriptReader& reader={});                                  // 0xc78f10
} // namespace UICustomAI
} // namespace Moho
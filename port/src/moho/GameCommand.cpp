#include "GameCommand.h"
#include "LuaCallObserver.h"
#include "LuaUtility.h"
#include "ScenarioPath.h"
#include "gpg/Str.h"
#include <cstring>

namespace Moho {
namespace {
constexpr const char* launch="StartCommandLineSession";
struct RestoreTop {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreTop() { lua_settop(L,top); }
};
} // namespace

std::string GameCommand::MapPath(const char* name) {
    if (!name || !*name) return {};
    if (std::strchr(name,'/') || std::strchr(name,'\\')) return name;
    return ScenarioPath(name);
}

LuaObject GameCommand::StartSession(const LuaObject& function,const char* map,bool perf) {
    lua_State* L=function.State();
    if (!L) throw LuaRuntimeError(launch);
    RestoreTop stack{L};
    if (!function.Push()) throw LuaRuntimeError(launch);
    lua_pushstring(L,map);
    lua_pushboolean(L,perf);
    if (LuaCallback(L,2,1,launch)) {
        auto* error=lua_tostring(L,-1);
        throw LuaRuntimeError(error?error:launch);
    }
    return LuaObject(L,-1);
}

bool GameCommand::StartScenario(const char* map,bool perf) const {
    if (!user || !map) return false;
    try {
        auto fn=LuaImportedField(user,"/lua/SinglePlayerLaunch.lua",launch);
        StartSession(fn,map,perf);
        return true;
    } catch (const std::exception& error) {                                    // 0xc9a49c
        if (message) {
            auto text=gpg::STR_Printf("Unable to launch %s:\n%s",map,error.what());
            message("StartScenario Error",text.c_str());
        }
        return false;
    }
}
} // namespace Moho

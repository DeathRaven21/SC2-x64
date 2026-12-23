#pragma once
#include "LuaObject.h"
#include <functional>
#include <string>

namespace Moho {
struct GameCommand {
    lua_State* user=nullptr;
    std::function<void(const char* title,const char* text)> message;

    static std::string MapPath(const char* name);                               // 0xc9a320
    static LuaObject StartSession(const LuaObject&,const char* map,bool perf);  // 0xca4660
    bool StartScenario(const char* map,bool perf) const;                        // 0xc9a3e0
};
} // namespace Moho

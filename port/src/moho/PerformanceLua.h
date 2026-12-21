#pragma once
#include "LuaBindings.h"
#include "PerformanceLog.h"

namespace Moho {

struct PerformanceLua {
    EngineStats* stats = nullptr; // uses EngineStats::Get() when null
    PerformanceLogIO io;
    void (*message)(const char* title,const char* text) = nullptr;
    void (*requestExit)() = nullptr;

    static const LuaBinding bindings[2];
    void Register(lua_State*);
};

} // namespace Moho

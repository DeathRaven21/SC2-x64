#include "PerformanceLua.h"
#include "gpg/Str.h"

namespace Moho {

static int BeginLogging(lua_State* state) { // 0x41a3d0, 0x41a440
    auto& host=*static_cast<PerformanceLua*>(LuaBindingContext(state));
    auto& stats=host.stats ? *host.stats : EngineStats::Get();
    const char* name=LuaArgument(state,1).ToString();
    // An empty name reuses mLogName. Treat a missing argument the same
    // way instead of dereferencing a null pointer as the x86 code would.
    BeginLoggingStats(stats,name);
    return 0;
}

static int EndLogging(lua_State* state) { // 0x41a530, 0x41a5a0
    auto& host=*static_cast<PerformanceLua*>(LuaBindingContext(state));
    auto& stats=host.stats ? *host.stats : EngineStats::Get();
    LuaStack stack(state);
    stack.SetTop(1);
    const float score=EndLoggingStats(stats,host.io);
    if (stack[1].IsNil() || stack[1].ToBoolean()) {
        const auto text=gpg::STR_Printf(
            "Performance test run complete!\n\nYour 'SupComMark' composite score is: %7.0f   (higher is better)"
            "\n\nComplete performance results can be found at: %s\n",
            double(score),stats.mLogPath.c_str());
        if (host.message) host.message("Complete!",text.c_str());
        if (host.requestExit) host.requestExit();
    }
    return 0;
}

const LuaBinding PerformanceLua::bindings[2]={ // 0x41a3e0, 0x41a540
    {"BeginLoggingStats","Begin logging stats",BeginLogging},
    {"EndLoggingStats","EndLoggingStats(bool exit) - End logging stats and optionally exit app",EndLogging}
};

void PerformanceLua::Register(lua_State* state) {
    RegisterLuaBindings(state,bindings,2,this);
}

} // namespace Moho

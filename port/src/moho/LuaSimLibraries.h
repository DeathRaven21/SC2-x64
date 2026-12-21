#pragma once
#include <cstdint>
struct lua_State;

namespace Moho {
// LuaPlus keeps these counters and optimizer switches on the global state.
struct LuaSimOptions {
    std::uint64_t ticks138=0;
    bool flag140=false;
    std::uint64_t ticks148=0;
    void ResetProfile();
};
LuaSimOptions& SimOptions(lua_State*);
unsigned LuaOptimizerFlags(lua_State*);
void RegisterSimLibraries(lua_State*);
} // namespace Moho

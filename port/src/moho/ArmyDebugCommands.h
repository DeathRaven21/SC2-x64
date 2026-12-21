#pragma once

struct lua_State;

namespace Moho {
class AiBrainLuaHost;

// The host is borrowed for the lifetime of the VM, like the AI bindings.
void SIM_SetDebugLuaHost(lua_State*,AiBrainLuaHost*);
void SIM_RegisterArmyDebugCommands();
} // namespace Moho

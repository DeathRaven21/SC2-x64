#pragma once
struct lua_State;

namespace Moho {
// Game data scripts extend the standard table library, use 32-bit flags
// and need debug.getinfo and debug.setmetatable during initialization.
void RegisterGameLibraries(lua_State*);
// The normal VFS-backed loader exposes the engine file and logging APIs.
void RegisterGameDataBindings(lua_State*);
} // namespace Moho

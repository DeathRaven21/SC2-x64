#pragma once
#include "LuaBindings.h"
#include <string>
#include <vector>

namespace Moho {

// Resolve a virtual script and its registered hooks, evaluate in the
// optional environment, and restore the caller's Lua stack.
bool DoScript(lua_State*, const char* path, const LuaReference* environment = nullptr); // 0x503090
// Evaluate a caller-selected, already resolved sequence in one Lua chunk.
struct CVirtualFileSystem;
bool DoScriptFiles(lua_State*,CVirtualFileSystem&,std::vector<std::string>,
                   const LuaReference* environment = nullptr);                 // 0x503590
extern const LuaBinding DoScriptBindings[2];
void RegisterDoScript(lua_State*);

} // namespace Moho

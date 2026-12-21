#pragma once
#include <string_view>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace gpg {

// Accept both packed SC2 bytecode and source copied from the editor.
// Keep the caller's storage and the original source line numbers intact.
inline int LoadLuaChunk(lua_State* state, std::string_view data, const char* name) {
    static_assert(sizeof(lua_Number)==4, "SC2 scripts require 32-bit Lua numbers");
    if (data.substr(0,3)=="\xef\xbb\xbf") data.remove_prefix(3);
    return luaL_loadbuffer(state,data.empty() ? "" : data.data(),data.size(),name);
}

} // namespace gpg

#pragma once
#include "stock_skirmish_native.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

namespace stockcampaign {
// Test drivers run in fresh working directories. The installed player
// never loads the test observer or writes a command recording here.
inline void ObserveRoute(lua_State* L) {
    std::ifstream input("watch.lua",std::ios::binary);
    stockskirmish::Require(bool(input),"missing campaign observer");
    std::string script{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
    stockskirmish::Require(!script.empty() && script.find('\0')==std::string::npos,"invalid campaign observer");
    lua_pushcfunction(L,[](lua_State* vm) -> int { std::puts(luaL_checkstring(vm,1));return 0; });
    lua_setglobal(L,"SC2_TEST_LOG");
    stockskirmish::Script(L,script.c_str());
    lua_pushnil(L);
    lua_setglobal(L,"SC2_TEST_LOG");
}
} // namespace stockcampaign

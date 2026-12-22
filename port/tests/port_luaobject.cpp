#include "../src/moho/LuaObject.h"
#include "gpg/CStringLess.h"
#include <cstdio>
#include <cstdlib>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

using namespace Moho;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Compare(const char* left, const char* right) {
    std::string text(left);
    int cmp = text.compare(right);
    std::printf("%d %d %u ", gpg::CStringLessNoCase{}(left, right), (cmp > 0) - (cmp < 0),
                unsigned(static_cast<unsigned char>(text[text.size() / 2])));
}
static int Noop(lua_State*) { return 0; }
static lua_State* root;
static void Probe(unsigned kind, bool coroutine, bool negative, int padding) {
    lua_State* input = coroutine ? lua_newthread(root) : root;
    for (int j = 0; j < padding; ++j) lua_pushinteger(input, j);
    void* payload = nullptr;
    switch (kind) {
        case 0: lua_pushnil(input); break;
        case 1: lua_pushboolean(input, 1); break;
        case 2:
            payload = padding ? &root : nullptr;
            lua_pushlightuserdata(input, payload);
            Check(lua_gettop(input)==padding+1 && lua_type(input,-1)==LUA_TLIGHTUSERDATA);
            Check(lua_touserdata(input,-1)==payload);
            break;
        case 3: lua_pushnumber(input, 5.25); break;
        case 4: lua_pushstring(input, "text"); break;
        case 5: lua_newtable(input); break;
        case 6: payload = lua_newuserdata(input, 8); break;
        case 7: Check(!luaL_loadstring(input, "return 27")); break;
        case 8: lua_pushcfunction(input, Noop); break;
    }
    int index = negative ? -1 : padding + 1;
    Check(LuaUserdata(input, index) == payload);
    LuaObject first(input, index), copy(first), assigned(input, 1);
    assigned = copy;
    Check(first.State() == root && assigned.State() == root && copy.State() == root);
    std::printf("%d%d%d%d ", LuaIsUserdata(input, index), first.IsUserdata(),
                LuaIsFunction(input, index), LuaIsFunction(input, padding + 2));
    LuaPop(input, padding + 1);
    if (coroutine) LuaPop(root, 1);
    lua_gc(root, LUA_GCCOLLECT, 0);

    Check(first.Push());
    auto arg = assigned.PushArgument();
    Check(arg.State() == root && arg.IsPresent() && lua_rawequal(root, 1, 2));
    Check(LuaUserdata(root, 2) == payload);
    std::printf("%d %d%d ", lua_gettop(root), LuaIsUserdata(root, 2), LuaIsFunction(root, 2));
    copy.Release();
    assigned.Release();
    Check(!assigned.Push() && !copy.State());
    LuaPop(root, 2);
    Check(first.Push());
    std::printf("%d", lua_gettop(root));
    first.Release();
    lua_settop(root, 0);
}
#include "luaobject_script.inc"

int main(int argc, char** argv) {
    root = luaL_newstate();
    Check(root);
    int result = Run(argc > 1 ? std::atoi(argv[1]) : 648);
    lua_close(root);
    return result;
}

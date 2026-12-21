#pragma once
#include "../src/moho/ScriptState.h"
#include "../src/moho/UnitWeapon.h"
#include <cstdio>
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace weaponvm {
struct Script {
    Moho::ScriptState state;
    Moho::UnitWeapon weapon;
    explicit Script(const char* script) {
        auto* L=state.Get();
        Moho::CScriptObject::Register(L);
        if (state.Run(script,"@weapon")) std::abort();
        lua_getglobal(L,"weapon");
        if (!weapon.CScriptObject::Attach(Moho::LuaObject(L,-1))) std::abort();
        lua_settop(L,0);
    }
    void Events() {
        auto* L=state.Get();
        if (lua_gettop(L)) std::abort();
        lua_getglobal(L,"result");
        std::printf("[%s]",lua_tostring(L,-1));
        lua_pop(L,1);
        lua_pushliteral(L,"");lua_setglobal(L,"result");
    }
};
} // namespace weaponvm

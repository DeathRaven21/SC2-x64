#pragma once
#include "../src/moho/MauiControl.h"
#include "../src/moho/ScriptState.h"
#include "maui_host.h"
extern "C" {
#include <lua.h>
}

namespace maui64 {
struct State {
    Moho::ScriptState vm;
    State() { Run(mauitest::intro); }
    void Run(const char* code) {
        int previous=lua_gettop(vm.Get());
        if (vm.Run(code,"@fixture")) {
            std::fprintf(stderr,"%s -> %s\n",code,lua_tostring(vm.Get(),-1));
            std::abort();
        }
        mauitest::Check(previous==lua_gettop(vm.Get()));
    }
    Moho::LuaObject Global(const char* name) {
        lua_getglobal(vm.Get(),name);
        Moho::LuaObject out(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        return out;
    }
    std::string Result() {
        lua_getglobal(vm.Get(),"result");
        std::string s=lua_tostring(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        return s;
    }
};
} // namespace maui64

#pragma once
#include "ai_brain_lua.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/Unit.h"

namespace unitmethods64 {
using namespace aibrain64;
template<class Methods> struct Scene : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    Methods methods{game.groups};
    Unit actor;
    Scene(const char* first,const char* init) {
        gpg::SER_RunHelpers();
        game.Describe(first,"moho.entity_methods",true);
        game.Initialize(init);
        Check(UnitMethods().Get(game.L).Push());
        lua_setglobal(game.L,"unit_methods");
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
    }
    void Sample(const char* script="sample()") {
        aibrain64::Run(game.vm,script);
        std::puts(Result(game.vm).c_str());
    }
};
} // namespace unitmethods64

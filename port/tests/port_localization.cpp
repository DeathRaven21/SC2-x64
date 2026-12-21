#include "../src/moho/Localization.h"
#include "../src/moho/LuaObject.h"
#include "../src/moho/ScriptState.h"
#include <cstdio>
#include <cstdlib>
extern "C" {
#include <lua.h>
}

static Moho::ScriptState* script;
static int Evaluate(const char* text) { return script->Run(text,"@fixture"); }
static void Setup() {
    auto* state=script->Get();
    for (auto& binding:Moho::LocalizationBindings)
        std::printf("%s <global> %s\n",binding.name,binding.Help());
    Moho::LOC_RegisterLua(state);
    if (Evaluate("assert(GetXboxLanguageId()=='us' and GetXboxLocaleRatingsId()=='')")) std::abort();
    lua_pushliteral(state,"sentinel");
    for (auto* code:{"LOC=function(x) error('failure',0) end","LOC=function(x) return {} end"}) {
        if (Evaluate(code)) std::abort();
        try { Moho::LOC(state,"value"); std::abort(); }
        catch (const Moho::LuaRuntimeError&) {}
        if (lua_gettop(state)!=1) std::abort();
    }
}

static auto Translate(const char* text) {
    auto* state=script->Get();
    auto result=Moho::LOC(state,text);
    if (lua_gettop(state)!=1 || std::string(lua_tostring(state,1))!="sentinel") std::abort();
    return result;
}

#include "localization_script.inc"

int main(int argc,char** argv) {
    Moho::ScriptState state;
    script=&state;
    return Run(argc>1 ? std::atoi(argv[1]) : 512);
}

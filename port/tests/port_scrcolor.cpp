#include "../src/moho/ScriptColor.h"
#include "../src/moho/ScriptState.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
extern "C" {
#include <lua.h>
}

namespace scriptcolor {
using namespace Moho;
static std::unique_ptr<ScriptState> state;
static std::string Start() {
    state=std::make_unique<ScriptState>();
    auto* L=state->Get();
    RegisterScriptColorBindings(L);
    std::printf("%s\n%s\n",ScriptColorBindings[0].name,ScriptColorBindings[0].help);
    if (state->Run("result=table.concat(EnumColorNames(),',')","@fixture")) std::abort();
    lua_getglobal(L,"result");
    std::string names=lua_tostring(L,-1);
    lua_pop(L,1);
    lua_pushnumber(L,123456);
    if (SCR_Color(LuaObject(L,-1))) std::abort();
    lua_pop(L,1);
    return names;
}
static void Probe(const std::string& text,uint32_t seed) {
    uint32_t color=seed;
    auto* L=state->Get();
    bool ok=SCR_ParseColor(text.c_str(),color);
    lua_pushstring(L,text.c_str());
    auto object=LuaObject(L,-1);
    lua_pop(L,1);
    auto formatted=SCR_ColorObject(L,seed);
    auto raw=SCR_Color(formatted);
    if (raw!=seed || !formatted.Push()) std::abort();
    std::printf("%d %08x %08x %08x %s\n",int(ok),color,SCR_Color(text),SCR_Color(object),
                lua_tostring(L,-1));
    lua_pop(L,1);
    if (lua_gettop(L)) std::abort();
}
static void Finish() { state.reset(); }
} // namespace scriptcolor
#include "scrcolor_script.inc"
int main(int argc,char** argv) { return scriptcolor::Run(argc>1?unsigned(std::atoi(argv[1])):2048); }

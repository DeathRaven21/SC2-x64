#include "../src/moho/ScriptState.h"
#include "gpg/Log.h"
#include "../src/moho/LuaTable.h"
#include <cstdio>
#include <cstdlib>
extern "C" {
#include <lua.h>
}

struct Output : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        std::printf("%d %s\n",category,text.c_str());
    }
};

static void Test(const char* script) {
    Moho::ScriptState state;
    auto* L=state.Get();
    if (state.Run(script,"@fixture") || lua_gettop(L)) std::abort();
    lua_getglobal(L,"test");
    lua_getfield(L,-1,"item");
    lua_getfield(L,-1,"word");
    std::printf("%s\n",lua_tostring(L,-1));
    lua_pop(L,2);
    lua_pushnil(L);
    if (!lua_next(L,-2)) std::abort();
    lua_remove(L,-1);
    lua_remove(L,-1);
    Moho::LuaObject table(L,-1);
    lua_pop(L,1);
    Moho::LuaTableIterator it(table);
    for (int n=0;n<2;++n) {
        if (!it || Moho::LuaIsNil(it.Key()) || !Moho::LuaIsTable(it.Value())) std::abort();
        auto word=Moho::LuaRawField(it.Value(),"word");
        if (Moho::LuaIsNil(word) || !Moho::LuaIsNil(Moho::LuaRawField(it.Value(),"absent")))
            std::abort();
        const char* text=word.PushArgument().ToString();
        std::printf("%s\n",text);
        lua_pop(L,1);
        ++it;
        if (it || lua_gettop(L)) std::abort();
        if (!n) it.Reset();
    }
    for (const char* global:{"io","os","package","debug","dofile","loadfile"}) {
        lua_getglobal(L,global);
        if (!lua_isnil(L,-1)) std::abort();
        lua_pop(L,1);
    }
    if (!state.Run("LOG()","@missing") || lua_gettop(L)!=1) std::abort();
}

#include "scriptstate_script.inc"
int main(int argc,char** argv) {
    Output output;
    gpg::GetLogBuffer()->AddTarget(&output);
    return RunCases(argc>1 ? std::atoi(argv[1]) : 256);
}

#include "../src/moho/ScriptState.h"
#include "../src/moho/DiskLua.h"
#include "../src/moho/VirtualFileSystem.h"
#include <cstdio>
#include <cstdlib>
extern "C" {
#include <lua.h>
}
namespace disk_lua {
using namespace Moho;
static std::unique_ptr<ScriptState> state;
static std::string Eval(const char* script) {
    auto L=state->Get();
    if (state->Run(script,"@fixture")!=0) {
        std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
        std::abort();
    }
    lua_getglobal(L,"result");
    auto text=lua_tostring(L,-1);
    if (!text) std::abort();
    std::string result(text);
    lua_pop(L,1);
    if (lua_gettop(L)) std::abort();
    return result;
}
static void Begin() {
    state=std::make_unique<ScriptState>();
    auto* L=state->Get();
    lua_pushstring(L,"entry");
    lua_newtable(L);
    lua_pushstring(L,"disk");
    if (lua_gettop(L)!=3) std::abort();
    lua_rawseti(L,2,3);
    if (lua_gettop(L)!=2 || !lua_istable(L,2)) std::abort();
    lua_settable(L,LUA_GLOBALSINDEX);
    if (lua_gettop(L) || Eval("result=entry[3]")!="disk") std::abort();
    for (auto& entry:DiskBindings) std::printf("%s\n%s\n",entry.name,entry.Help());
    DISK_RegisterLua(state->Get());
    auto fs=DISK_CreateFileSystem({},".");
    fs->AddSearchPath("tmp_disklua","/",true);
    fs->AddSearchPath("tmp_disklua/zip.scd","/zip",false);
    DISK_SetFileSystem(std::move(fs));
}
static void End() {
    state.reset();
    DISK_SetFileSystem({});
}
} // namespace disk_lua
#include "disklua_script.inc"

int main(int argc,char** argv) {
    return disk_lua::Run(argc>1 ? std::atoi(argv[1]) : 128);
}

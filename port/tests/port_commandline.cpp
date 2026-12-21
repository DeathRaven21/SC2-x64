#include "../src/moho/CommandLine.h"
#include "gpg/LuaChunk.h"
#include "float_fixture.h"
extern "C" {
#include <lualib.h>
}

using Moho::CommandLine;
static lua_State* L;
static void Log(const char* name) { std::printf("log[%s] ",name); }
static int Insert(lua_State* s) {
    if (lua_gettop(s)!=3 || !lua_istable(s,1)) std::abort();
    std::printf("%d:[%s] ",int(lua_tointeger(s,2)),lua_tostring(s,3));
    lua_pushvalue(s,lua_upvalueindex(1));
    lua_insert(s,1);
    lua_call(s,3,0);
    return 0;
}
static void Setup() {
    L=luaL_newstate();
    if (!L) std::abort();
    luaopen_table(L);
    lua_getfield(L,-1,"insert");
    lua_pushcclosure(L,Insert,1);
    lua_setfield(L,-2,"insert");
    lua_pop(L,1);
    for (auto& x:CommandLine::bindings) std::printf("%s <global> %s\n",x.name,x.Help());

    const char* argv[]={"game.exe","/start","A","B"};
    CommandLine command(4,argv);
    command.Register(L);
    command.log=[](const char*) {};
    if (command.Find("/start",-1) || command.Find("/start",2147483647)) std::abort();
    for (const char* src:{"return GetCommandLineArg('/start',-1)","return GetCommandLineArg()",
                           "return HasCommandLineArg(false)"}) {
        if (gpg::LoadLuaChunk(L,src,"cli") || lua_pcall(L,0,1,0) || !lua_isboolean(L,-1) ||
            lua_toboolean(L,-1)) std::abort();
        lua_pop(L,1);
    }
}
static void Query(int argc,const char* const* argv,const char* key,unsigned n,unsigned mode) {
    CommandLine cmd(argc,argv);
    cmd.Register(L);
    cmd.log=Log;
    std::printf("[%s] ",cmd.Join().c_str());
    std::vector<std::string> out{"old","old data long enough for the heap","last"};
    if (cmd.Find(nullptr,0,&out)) std::abort();
    const bool found=cmd.Find(key,int(n),&out);
    if (found!=cmd.Find(key,int(n))) std::abort();
    std::printf("%d ",int(found));
    for (auto& x:out) std::printf("[%s]",x.c_str());
    lua_getglobal(L,"HasCommandLineArg");
    lua_pushstring(L,key);
    if (lua_pcall(L,1,LUA_MULTRET,0) || lua_gettop(L)!=1 || !lua_isboolean(L,1)) std::abort();
    std::printf(" %d ",lua_toboolean(L,1));
    lua_settop(L,0);
    lua_getglobal(L,"GetCommandLineArg");
    if (mode==5) lua_pushnumber(L,42); else lua_pushstring(L,key);
    if (mode==1) lua_pushnil(L);
    if (mode==2 || mode==5) lua_pushnumber(L,float(n)+0.75f);
    if (mode==3) lua_pushstring(L,std::to_string(n).c_str());
    if (mode==4) lua_pushstring(L,"invalid");
    if (lua_pcall(L,lua_gettop(L)-1,LUA_MULTRET,0) || lua_gettop(L)!=1) std::abort();
    if (lua_istable(L,1)) {
        std::printf("table%u",unsigned(lua_objlen(L,1)));
        for (unsigned i=1;i<=lua_objlen(L,1);++i) {
            lua_rawgeti(L,1,int(i));
            std::printf("[%s]",lua_tostring(L,-1));
            lua_pop(L,1);
        }
    } else if (lua_isboolean(L,1)) std::printf("bool%d",lua_toboolean(L,1));
    else std::abort();
    lua_settop(L,0);
}
static void Finish() { lua_close(L); }
#include "commandline_script.inc"
int main(int argc,char** argv) { return Exercise(argc>1?std::atoi(argv[1]):3000); }

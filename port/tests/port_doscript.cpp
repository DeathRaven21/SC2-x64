#include "../src/moho/DoScript.h"
#include "../src/moho/BackgroundTask.h"
#include <stdexcept>
#include "../src/moho/DiskBootstrap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ShaderPresets.h"
#include "gpg/Log.h"
#include <cstdio>
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace do_script {
using namespace Moho;
static std::unique_ptr<ScriptState> state;
struct Log : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        if (!text.compare(0,7,"Hooked ")) std::printf("L[%s]",text.c_str());
    }
};
static Log log;
static void Begin() {
    state=std::make_unique<ScriptState>();
    for (auto& item:DoScriptBindings) std::printf("%s\n%s\n",item.name,item.Help());
    RegisterDoScript(state->Get());
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    DISK_AddHook("/hook");
    gpg::GetLogBuffer()->AddTarget(&log);
}
static void Mount(const char* local,const char* prefix,bool directory) {
    DISK_GetFileSystem()->AddSearchPath(local,prefix,directory);
}
static void Eval(const char* script) {
    if (state->Run(script,"@fixture")) {
        std::fprintf(stderr,"script error: %s\n",lua_tostring(state->Get(),-1));
        std::abort();
    }
    if (lua_gettop(state->Get())) std::abort();
}
static std::string Result() {
    auto L=state->Get();
    lua_getglobal(L,"result");
    std::string result(lua_tostring(L,-1));
    lua_pop(L,1);
    return result;
}
static bool Execute(const char* path,bool local) {
    auto L=state->Get();
    lua_getglobal(L,"box");
    LuaReference env(L,-1);
    bool result=DoScript(L,path,local ? &env : nullptr);
    if (lua_gettop(L)!=1 || !lua_istable(L,-1)) std::abort();
    lua_pop(L,1);
    return result;
}
static void Shader(const char* path) {
    ShaderPresets presets;
    if (!presets.Load(nullptr,path)) std::abort();
    for (auto* map:{&presets.samplers,&presets.renderStates}) {
        if (map->size()!=1) std::abort();
        for (auto& entry:*map) {
            std::printf("[%s]",entry.first.c_str());
            for (auto& v:entry.second) std::printf(" %u:%x:%x",v.state,v.value,v.extra);
        }
    }
}
// Native probes for the C++ catch handlers at 0x5030fe and 0x50310e.
// MSVC exception objects cannot cross the offline loader boundary.
struct FailingFiles final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char* path,DiskFileInfo*) override {
        if (*path=='a') throw XBackgroundTaskAborted{};
        throw std::runtime_error("file system error");
    }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
static void End() {
    gpg::GetLogBuffer()->RemoveTarget(&log);
    auto* L=state->Get();
    lua_pushinteger(L,77);
    if (DoScript(L,"/runtime.lua") || lua_gettop(L)!=1 || lua_tointeger(L,1)!=77) std::abort();
    // 0xc45e00 supplies the two resolved paths directly. Verify that the
    // second script sees the first script's locals and that no other hooks
    // are inserted between them.
    {
        auto& fs=*DISK_GetFileSystem();
        lua_newtable(L);
        LuaReference env(L,-1);
        lua_pushliteral(L,"");
        lua_setfield(L,-2,"trace");
        if (!DoScriptFiles(L,fs,{fs.Resolve("/main.lua"),fs.Resolve("/hook/main.lua")},&env) ||
            lua_gettop(L)!=2) std::abort();
        lua_getfield(L,-1,"trace");
        if (!lua_isstring(L,-1) || std::string(lua_tostring(L,-1))!="BBH") std::abort();
        lua_pop(L,2);
    }
    DISK_SetFileSystem(std::make_unique<FailingFiles>());
    for (auto name:{"abort","exception"}) {
        if (DoScript(L,name) || lua_gettop(L)!=1 || lua_tointeger(L,1)!=77) std::abort();
    }
    lua_pop(L,1);
    state.reset();
    DISK_SetFileSystem({});
}
} // namespace do_script
#include "doscript_script.inc"

int main(int argc,char** argv) {
    return do_script::Run(argc>1 ? std::atoi(argv[1]) : 220);
}

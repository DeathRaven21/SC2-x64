#include "../src/moho/LuaUtility.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Disk.h"
#include "../src/moho/ThreadDispatch.h"
#include "luautil_fixture.h"
extern "C" {
#include <lua.h>
}

namespace util {
using namespace Moho;
struct OutputHandler : IConOutputHandler {
    void Output(const char* line) override { std::puts(line); }
};
struct Files final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char*,DiskFileInfo*) override { std::abort(); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char* name,DiskFileInfo* info) override {
        Check(!info);
        return Info(name);
    }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    OutputHandler output;
    Native() {
        MainThreadDispatcher().RegisterCurrentThread();
        AddConsoleOutputHandler(output);
        DISK_SetFileSystem(std::make_unique<Files>());
        RegisterLuaUtilities(L);
        for (auto& b:LuaUtilityBindings) Metadata(b.name,"<global>",b.help);
        Run("assert(STR_Utf8SubString('a',2,-1)==''); function import(k) error(k) end");
        auto bad=LuaImport(L,"missing");
        Check(!lua_gettop(L) && bad.Push() && lua_isnil(L,-1));
        lua_pop(L,1);
    }
    void Console() {
        auto& c=Moho::Console::Get();
        auto* cmd=c.Find("getversion");
        Check(cmd!=nullptr);
        Metadata(cmd->Name(),"console",cmd->Help());
        c.Execute("GetVersion");
    }
    bool Exists(const char* key) { return LuaResourceExists(key); }
    void Output() {
        lua_getglobal(L,"out");
        std::puts(lua_tostring(L,-1));
        lua_pop(L,1);
    }
    void Import(const char* key) {
        lua_pushliteral(L,"marker");
        auto object=LuaImport(L,key);
        Check(lua_gettop(L)==1 && !std::strcmp(lua_tostring(L,1),"marker"));
        lua_getglobal(L,"record");
        Check(object.Push());
        Check(lua_pcall(L,1,0,0)==0);
        lua_pop(L,1);
    }
    void Run(const std::string& text) {
        if (!vm.Run(text,"@fixture") && !lua_gettop(L)) return;
        std::fprintf(stderr,"script: %s\n",lua_tostring(L,-1));
        std::abort();
    }
};
} // namespace util
int main(int argc,char** argv) {
    return util::Run<util::Native>(argc>1 ? std::atoi(argv[1]) : 512);
}

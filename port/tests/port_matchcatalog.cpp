#include "matchcatalog_fixture.h"
#include "../src/moho/MatchmakingCatalog.h"
#include "../src/moho/Disk.h"
#include "../src/moho/LuaBindings.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace matchcatalog {
using namespace Moho;
struct Files final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char* path,DiskFileInfo* info) override {
        Check(!info);
        return path;
    }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char* path,const char* mask,bool recurse) override {
        Check(!std::strcmp(path,"/maps") && !std::strcmp(mask,"*_scenario.lua") && recurse);
        return Paths();
    }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Native {
    ScriptState vm;
    MatchmakingCatalog catalog;
    Files files;
    void Script(const std::string& code) { Check(!vm.Run(code,"@catalog")); }
    void Scan() {
        catalog.Scan(vm.Get(),files,[](lua_State* L,const MatchmakingCatalog::Names& paths,const LuaReference* env) {
            Check(paths.size()==2 && paths.front()=="/lua/dataInit.lua");
            lua_getglobal(L,"scan");
            lua_pushstring(L,paths[1].c_str());
            Check(env->Push() && !lua_pcall(L,2,0,0));
            return true;
        });
        Check(!lua_gettop(vm.Get()));
    }
    void Report() const {
        for (auto* list:{&catalog.ranked,&catalog.oneVsOne,&catalog.twoVsTwo,&catalog.threeFFA,&catalog.fourFFA}) {
            std::printf(" %u",U(list->size()));
            for (auto& item:*list) Entry(item.c_str());
        }
    }
    std::string Flag(int faction,int color) {
        auto flag=MatchmakingCatalog::Flag(vm.Get(),faction,color,[](lua_State* L,const char* path,const LuaReference* env) {
            if (!Open(path)) return false;
            lua_getglobal(L,"colors");
            Check(env->Push() && !lua_pcall(L,1,0,0));
            return true;
        });
        Check(!lua_gettop(vm.Get()));
        return flag;
    }
    void Clear() { catalog={}; }
};
} // namespace matchcatalog
int main(int argc,char** argv) { return matchcatalog::Run<matchcatalog::Native>(argc,argv); }
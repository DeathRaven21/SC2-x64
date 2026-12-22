#include "ScenarioInfo.h"
#include "ScriptState.h"
#include "DiskBootstrap.h"
#include "scenarioinfo_fixture.h"
extern "C" {
#include <lua.h>
}

namespace scenarioinfo {
using namespace Moho;
struct Native {
    ScriptState vm;
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto prefix:{"/lua","/maps"}) DISK_GetFileSystem()->AddSearchPath(dir,prefix,true);
        Expect(!vm.Run(begin,"@fixture"));
    }
    void Run(const char* path) {
        auto* L=vm.Get();
        auto result=ReadScenarioInfo(L,path);
        Expect(!lua_gettop(L) && result.Push());
        lua_setglobal(L,"probe");
        result.Release();
        Expect(!vm.Run(inspect,"@fixture"));
        lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));
        lua_pop(L,1);
    }
    ~Native() { DISK_SetFileSystem({}); }
};
} // namespace scenarioinfo

int main(int argc,char** argv) { return scenarioinfo::Run<scenarioinfo::Native>(argc,argv); }

#include "frontmods_fixture.h"
#include "../src/moho/FrontendMods.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimLuaArchive.h"
#include "../src/moho/LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace frontmods {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    void Script(const std::string& code) {
        Check(!vm.Run(code,"@frontmods") && !lua_gettop(L));
    }
    void Assign(const char* name) {
        auto root=SimGlobals(L);
        LuaRawAssign(LuaRawField(root,"root"),name,LuaRawField(root,"value"));
        Check(!lua_gettop(L));
    }
    void Update(bool load) {
        lua_pushliteral(L,"guard");
        if (load) LoadOfficialSessionMods(L);
        else ClearSessionMods(L);
        Check(lua_gettop(L)==1 && std::string(lua_tostring(L,1))=="guard");
        lua_pop(L,1);
    }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string value=lua_tostring(L,-1);
        lua_pop(L,1);
        return value;
    }
};
} // namespace frontmods
int main(int argc,char** argv) { return frontmods::Run<frontmods::Native>(argc,argv); }
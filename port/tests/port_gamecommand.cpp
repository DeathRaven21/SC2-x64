#include "GameCommand.h"
#include "LuaUtility.h"
#include "ScriptState.h"
#include "gamecommand_fixture.h"
extern "C" {
#include <lua.h>
}

namespace gamecommand {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    GameCommand command{L,Dialog};
    Native() {
        Check(!vm.Run(Script(),"@fixture"));
        lua_pushliteral(L,"marker");
    }
    std::string Path(const char* map) { return command.MapPath(map); }
    void Fail() {
        Check(!command.StartScenario("error-map",false));
        Check(!GameCommand{}.StartScenario("x",false));
        Check(lua_gettop(L)==1);
    }
    std::string Result(const char* key) {
        Check(lua_gettop(L)==1 && !std::strcmp(lua_tostring(L,1),"marker"));
        lua_getglobal(L,key);
        auto* text=lua_tostring(L,-1);
        Check(text);
        std::string value=text;
        lua_pop(L,1);
        return value;
    }
    std::string Scenario(const char* path,bool perf) {
        Check(command.StartScenario(path,perf));
        return Result("trace");
    }
    std::string Direct(const char* path,bool perf) {
        Check(LuaImport(L,"/fixture").Push());
        LuaObject fn(L,-1);
        lua_pop(L,1);
        auto result=GameCommand::StartSession(fn,path,perf);
        Check(lua_gettop(L)==1);
        lua_getglobal(L,"record");
        Check(result.Push());
        Check(!lua_pcall(L,1,0,0));
        return Result("result");
    }
};
} // namespace gamecommand

int main(int argc,char** argv) { return gamecommand::Run<gamecommand::Native>(argc,argv); }

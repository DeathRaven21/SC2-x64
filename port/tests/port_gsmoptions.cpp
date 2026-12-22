#include "../src/moho/GSMOptions.h"
#include "../src/moho/ScenarioPath.h"
#include "../src/moho/ScriptState.h"
#include "gsmoptions_fixture.h"
extern "C" {
#include <lua.h>
}

namespace gsmoptions {
struct Native {
    Moho::ScriptState vm;
    std::string Path(const std::string& id) { return Moho::ScenarioPath(id); }
    std::string Options(bool empty) {
        auto* L=vm.Get();
        auto out=empty?Moho::gsm::EmptyOptions(L):Moho::gsm::DefaultOptions(L);
        Check(!lua_gettop(L) && out.Push());
        lua_setglobal(L,"probe");
        out.Release();
        Check(!vm.Run(inspect,"@fixture"));
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    }
};
} // namespace gsmoptions
int main(int argc,char** argv) { return gsmoptions::Run<gsmoptions::Native>(argc,argv); }

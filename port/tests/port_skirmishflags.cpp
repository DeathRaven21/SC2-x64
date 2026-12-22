#include "skirmishflags_fixture.h"
#include "FactionFlag.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishflags {
using namespace Moho;
struct Native {
    ScriptState vm;
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    Native() {
        Check(lobby.ColorFlag(0,0).empty());
        Check(!vm.Run(script,"@flags"));
        host.lua=vm.Get();
        host.reader=[](lua_State*,const char*,const LuaReference*) { return true; };
        Check(lobby.ColorFlag(0,0).empty());
        host.reader=[](lua_State* state,const char* path,const LuaReference* env) {
            if (!Reader(path)) return false;
            Check(env->Push());
            lua_getglobal(state,"palette");
            lua_getfield(state,-1,"GameColors");
            lua_setfield(state,-3,"GameColors");
            lua_pop(state,2);
            return true;
        };
    }
    std::string Faction(int race) { return SkirmishMenu::FactionName(race); }
    std::string Flag(int race,int index) {
        auto path=lobby.ColorFlag(race,index);
        Check(path==FactionFlag(host.lua,race,index,host.reader));
        Check(!lua_gettop(vm.Get()));
        return path;
    }
};
} // namespace skirmishflags
int main(int argc,char** argv) {
    return skirmishflags::Run<skirmishflags::Native>(argc,argv);
}

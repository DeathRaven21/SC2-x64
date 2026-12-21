#include "simtime_fixture.h"
#include "../src/moho/SimulationTime.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/LuaBinder.h"
extern "C" {
#include <lua.h>
}

namespace simtime {
using namespace Moho;
struct Native {
    static float Multiplier(int speed) { return GameSpeedMultiplier(speed); }
    static int Speed(float value) { return GameSpeedFromMultiplier(value); }
    static void Lua() {
        ScriptState vm;
        auto* L=vm.Get();
        LuaInitGroups groups;
        CScrLuaBinder binding(groups.core,SecondsPerTickBinding);
        groups.core.Apply(L);
        Check(!vm.Run(script,"@simtime") && !lua_gettop(L));
        Check(SecondsPerTickBinding.callback(L)==1 && lua_gettop(L)==1);
        Check(lua_type(L,1)==LUA_TNUMBER);
        Meta(binding.Name(),binding.Category(),binding.Help(),lua_tonumber(L,1));
        lua_pop(L,1);
    }
};
} // namespace simtime

int main(int argc,char** argv) { return simtime::Run<simtime::Native>(argc,argv); }

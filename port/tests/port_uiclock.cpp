#include "../src/moho/UIClock.h"
#include "../src/moho/ScriptState.h"
#include "uiclock_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uiclock {
using namespace Moho;
struct Native {
    int tick=0;
    float fraction=0;
    UIClock clock{&tick,&fraction,Elapsed};
    LuaInitGroups groups;
    UIClockBindings bindings{groups,clock};
    ScriptState vm;
    Native() {
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
    }
    std::int64_t Span(int h,int m,int s,int ms) { return UIMilliseconds(h,m,s,ms); }
    U ReadNumber(const char* name) {
        auto* L=vm.Get();
        lua_getglobal(L,name);
        U bits=Bits(lua_tonumber(L,-1));
        lua_pop(L,1);
        return bits;
    }
    void Run(Trial t) {
        if (t.i==1) clock.Register(vm.Get());
        tick=t.Tick();
        fraction=t.Fraction();
        auto* L=vm.Get();
        lua_pushnumber(L,t.Input());
        lua_setglobal(L,"arg");
        Check(!vm.Run(script,"@fixture") && !lua_gettop(L));
        std::printf("%08x %08x ",ReadNumber("game"),ReadNumber("system"));
        lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace uiclock
int main(int argc,char** argv) { return uiclock::Cases<uiclock::Native>(argc,argv); }

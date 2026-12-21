#include "../src/moho/LuaBinder.h"
#include "../src/moho/ScriptState.h"
#include "luabinder_fixture.h"
extern "C" {
#include <lua.h>
}

namespace luabinder {
using namespace Moho;
static int Echo(lua_State* L) { return lua_gettop(L) ? 1 : 0; }
static int Wrong(lua_State*) { std::abort(); }
struct Native {
    ScriptState vm;
    LuaInitGroups lists;
    LuaMetatableFactory parent,derived;
    CScrLuaBinder echo{lists.core,{"echo","first",Echo}};
    CScrLuaBinder duplicate{lists.core,{"echo","second",Wrong}};
    CScrLuaBinder method{lists.core,{"test","method",Echo},"class",&derived};
    CScrLuaClassBinder p{lists.core,"Parent",parent,"class"};
    CScrLuaClassBinder d{lists.core,"Derived",derived,"class"};
    CScrLuaClassBinder alias{lists.core,"Alias",derived,"class"};
    CScrLuaBaseClassSpec base{lists.core,derived,parent,"derived","parent"};
    CScrLuaClassBinder path;
    explicit Native(const std::string& s) : path(lists.core,s.c_str(),derived,"class") {
        Check(lists.Head()==&lists.sim && lists.sim.Next()==&lists.unsafe && lists.unsafe.Next()==&lists.user);
        Check(lists.user.Next()==&lists.core && !lists.core.Next() && !lists.core.Initialized());
        Check(lists.core.First()==&path && path.Next()==&base && base.Next()==&alias);
        Check(std::string(base.Name())=="base" && !*path.Help() && !echo.Next());
    }
    void Apply() {
        lists.core.Apply(vm.Get());
        Check(lists.core.Initialized() && !lists.user.Initialized());
        Check(lua_isnil(vm.Get(),1));
    }
    int Top() { return lua_gettop(vm.Get()); }
    bool Try(const std::string& s) { return TryLuaChunk(vm.Get(),s.c_str()); }
};
static void EdgeCases() {
    LuaInitGroups lists;
    ScriptState vm;
    LuaMetatableFactory factory;
    CScrLuaClassBinder path(lists.user,"bad.x",factory,nullptr);
    {
        CScrLuaBinder one(lists.user,{"echo","",Echo});
        Check(lists.user.First()==&one && one.Next()==&path);
    }
    Check(lists.user.First()==&path);
    int token=105;
    CScrLuaBinder tokenGetter(lists.core,{"token","",[](lua_State* L) {
        lua_pushinteger(L,*static_cast<int*>(LuaBindingContext(L)));
        return 1;
    }},"<global>",nullptr,&token);
    lists.core.Apply(vm.Get());
    Check(TryLuaChunk(vm.Get(),"assert(token()==105)"));
    Check(TryLuaChunk(vm.Get(),"bad=true"));
    try { lists.user.Apply(vm.Get()); std::abort(); }
    catch (const LuaRuntimeError&) {}
    Check(lua_gettop(vm.Get())==1 && lua_isnil(vm.Get(),1));
}
} // namespace luabinder
int main(int argc,char** argv) {
    luabinder::EdgeCases();
    return luabinder::Run<luabinder::Native>(argc>1 ? std::atoi(argv[1]) : 128);
}

#include "simlibs_fixture.h"
#include "../src/moho/LuaSimLibraries.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lstate.h>
}

namespace simlibs {
struct VM {
    Moho::ScriptState vm;
    lua_State* L=vm.Get();
    VM() {
        lua_pushinteger(L,42);
        Moho::RegisterSimLibraries(L);
        Check(lua_gettop(L)==1 && lua_tointeger(L,1)==42);
        lua_pop(L,1);
        auto& opt=Moho::SimOptions(L);
        opt.ticks138=opt.ticks148=~std::uint64_t(0);
        opt.flag140=true;
        Exec("profile.tick()");
        Check(!opt.ticks138 && !opt.ticks148 && !opt.flag140);
        Exec("before=io.stdout; savedPackage=package; savedOS=os");
        Moho::RegisterSimLibraries(L);
        Exec("assert(io.stdout==before and io.stdin~=before and io.stderr~=before "
             "and type(before)=='userdata' and savedPackage==package and savedOS==os) "
             "assert(not os.execute and not io.open and not package.loadlib and not loadfile) "
             "assert(type(serialize.tostring)=='function')");
    }
    void Exec(const char* text) {
        if (!vm.Run(text,"@fixture") && lua_gettop(L)==0) return;
        std::fprintf(stderr,"sim library: %s\n",lua_tostring(L,-1));
        std::abort();
    }
    static void Code(const Proto* p) {
        std::printf(" [%d",p->sizecode);
        for (int i=0;i<p->sizecode;++i) std::printf(" %x",unsigned(p->code[i]));
        std::putchar(']');
        for (int i=0;i<p->sizep;++i) Code(p->p[i]);
    }
    void Compile(const char* text) {
        Check(!luaL_loadstring(L,text) && lua_gettop(L)==1);
        Code(clvalue(L->top-1)->l.p);
        std::putchar('\n');
        lua_pop(L,1);
    }
    unsigned State() { return Moho::LuaOptimizerFlags(L); }
};
}
int main(int argc,char** argv) { return simlibs::Run<simlibs::VM>(argc,argv); }

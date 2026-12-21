#include "../src/moho/ScriptState.h"
#include "../src/moho/LuaObject.h"
#include "luaslots_fixture.h"
extern "C" {
#include <lua.h>
}

namespace luaslots {
using namespace Moho;
// Adjacent leaf at 0x5d6520 has no confirmed caller. Preserve its only
// operation in this comparison without inferring a Lua API for it.
constexpr unsigned Literal5D6520() { return 4; }
struct Driver {
    ScriptState vm;
    lua_State* state=vm.Get();
    void Push(const std::string& code) {
        if (vm.Run(code,"@fixture")) std::abort();
        lua_getglobal(state,"sample");
    }
    void Trace(int index) {
        LuaArgument arg(state,index);
        auto original=arg.Type();
        auto len=LuaLength(state,index);
        if (arg.Length()!=len || arg.Type()!=original) std::abort();
        std::printf("%d.%u ",original,len);
    }
    void Fetch(int key,int table) {
        auto arg=LuaArgument(state,table).RawGetI(key);
        if (arg.State()!=state || lua_gettop(state)!=2 || arg.Type()!=lua_type(state,2))
            std::abort();
        Trace(2);
        lua_pop(state,1);
    }
    void Userdata(unsigned size) {
        lua_newuserdata(state,size);
        LuaObject first(state,-1),second(first);
        first.Release();
        first.Release();
        Trace(-1);
        second.Release();
        if (first.State() || second.State()) std::abort();
        lua_pop(state,1);
    }
    void Clear() { lua_pop(state,1); }
};
}
int main(int argc,char** argv) {
    std::printf("%u\n",luaslots::Literal5D6520());
    return luaslots::Run<luaslots::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}

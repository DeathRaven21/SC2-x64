#include "../src/moho/EntityScript.h"
#include "../src/moho/Entity.h"
#include "../src/moho/ScriptState.h"
#include "cmdevents_fixture.h"
#include <memory>
extern "C" {
#include <lua.h>
}

namespace cmdevents {
using namespace Moho;
using Object=Entity;
struct Native {
    ScriptState state;
    lua_State* L=state.Get();
    std::unique_ptr<Object> object=std::make_unique<Object>();
    static int Drop(lua_State* L) {
        auto* self=static_cast<Native*>(lua_touserdata(L,lua_upvalueindex(1)));
        self->object.reset();
        return 0;
    }
    Native() {
        CScriptObject::Register(L);
        lua_pushlightuserdata(L,this);
        lua_pushcclosure(L,Drop,1);
        lua_setglobal(L,"DropNative");
        Require(!state.Run(setup,"@fixture"));
        lua_getglobal(L,"current");
        Require(object->CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        lua_pushliteral(L,"marker");
        // The x86 C++ exception handler cannot be entered from the compact
        // runner. Exercise script failure and recovery on native Lua here.
        Jump("Fail",true);
        Fire("Fail");
        Change("Fail","a","b");
        Require(lua_gettop(L)==1);
    }
    void Jump(const char* name,bool flag) { CallEntityMethod(*object,name,flag); }
    void Fire(const char* name) { CallEntityMethod(*object,name); }
    void Change(const char* name,const char* value,const char* previous) {
        CallEntityMethod(*object,name,value,previous);
    }
    void Trace() {
        Require(!object && lua_gettop(L)==1);
        lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));
        lua_pop(L,2);
    }
};
} // namespace cmdevents
int main(int argc,char** argv) {
    return cmdevents::Cases<cmdevents::Native>(argc,argv);
}

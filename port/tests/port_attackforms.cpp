#include "attackforms_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiAttackerLua.h"
#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
extern "C" {
#include <lua.h>
}

namespace attackforms {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Unit owner;
    Entity victim;
    CAiAttackerImpl a;
    LuaInitGroups groups;
    AiAttackerLuaBindings methods{groups};
    CScrLuaClassBinder effects{groups.sim,"moho.IEffect",EffectPrototype(),"IEffect"};
    Native() {
        CScriptObject::Register(L);
        lua_settop(L,0);
        a.mUnit=&owner;
    }
    void Apply() {
        groups.sim.Apply(L);
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
    }
    void Run(const std::string& s) { Check(!vm.Run(s,"@attackforms")); }
    void Attach() {
        lua_getglobal(L,"owner");Check(owner.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        lua_getglobal(L,"victim");Check(victim.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    void Notify(bool live) {
        CAiTarget target;
        if (live) { target.mType=1;target.mEntity.Set(&victim); }
        a.SetDesiredTarget(target);
        Check(!lua_gettop(L) && !owner.CScriptObject::mWeakHead);
    }
    void Show() {
        lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));
        lua_pop(L,1);
    }
    void Failure() {
        Run("owner.OnAttackerSetDesiredTarget=function() error('failed') end");
        Notify(true);
        Check(a.mDesired.mEntity.Get()==&victim);
    }
};
} // namespace attackforms

int main(int argc,char** argv) {
    return attackforms::Cases<attackforms::Native>(argc>1 ? std::atoi(argv[1]):512);
}

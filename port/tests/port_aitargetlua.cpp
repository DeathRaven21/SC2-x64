#include "aitargetlua_fixture.h"
#include "../src/moho/AiTargetLua.h"
#include "../src/moho/Entity.h"
#include "../src/moho/LuaVectors.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace targetlua {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Entity actor;
    Native() {
        CScriptObject::Register(L);
        lua_settop(L,0);
        RegisterLuaVectors(L);
        LuaInitGroups groups;
        AiTargetLuaBindings binding(groups);
        auto* form=groups.core.First();
        Binding(form->Name(),form->Category(),form->Help());
        groups.core.Apply(L);
        RunScript(setup);
        lua_getglobal(L,"actor");
        Check(actor.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        actor.mVariable.mTransform28.position={-3.5f,2,8.125f};
    }
    void RunScript(const std::string& s) {
        if (vm.Run(s,"@targetlua")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        if (lua_gettop(L)) std::fprintf(stderr,"Lua stack after %s has %d values\n",s.c_str(),lua_gettop(L));
        Check(!lua_gettop(L));
    }
    void Step(const std::string& script) {
        RunScript(script);
        lua_getglobal(L,"input");
        auto value=SCR_ReadAiTarget(L,-1);
        lua_pop(L,1);
        SCR_PushAiTarget(L,value);
        lua_setglobal(L,"output");
        RunScript("result=result..'>'..display(output)");
        lua_getglobal(L,"result");
        auto p=value.mPosition;
        U words[]{U(value.mType),0,0,floats::Bits(p.x),floats::Bits(p.y),floats::Bits(p.z),
                  U(value.mBone),U(value.mMobile)};
        Show(lua_tostring(L,-1),words,value.mEntity.Get()==&actor);
        lua_pop(L,1);
    }
};
} // namespace targetlua

int main(int argc,char** argv) {
    return targetlua::Run<targetlua::Native>(argc>1 ? std::atoi(argv[1]) : 512);
}

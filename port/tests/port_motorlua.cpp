#include "../src/moho/MotorLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/MotorArchive.h"
#include "../src/moho/ScriptState.h"
#include "motorlua_fixture.h"
extern "C" {
#include <lua.h>
}

namespace motorlua {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Entity entity;
    static void Setup() {
        Entity::RegisterReflection();
        LuaInitGroups groups;
        EntityLuaBindings entities(groups);
        MotorLuaBindings motors(groups);
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        gpg::SER_RunHelpers();
    }
    static void Finish() {
        Check(!MotorFallDown::InstanceCount() && !MotorSinkAway::InstanceCount());
    }
    void Run(const std::string& s) {
        // Also request motion from a thread, as unit effects do in game.
        bool thread=(anires::sequence%3==0) && (s.rfind("start(",0)==0 || s.rfind("replace(",0)==0);
        auto code=thread?"coroutine.wrap(function() "+s+" end)()":s;
        if (vm.Run(code.c_str(),"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    Native() {
        LuaInitGroups groups;
        EntityLuaBindings entities(groups);
        MotorLuaBindings motors(groups);
        CScriptObject::Register(L);
        groups.sim.Apply(L);
        lua_settop(L,0);
        Run(init);
        lua_getglobal(L,"entity");
        Check(entity.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    void Expired() {
        Run("local probe=moho.MotorFallDown.Whack;assert(not pcall(probe,{}));"
            "assert(not pcall(probe,first));assert(not pcall(probe,second))");
    }
    void Fall() {
        auto* m=dynamic_cast<MotorFallDown*>(entity.mMotion.get());
        Check(m && MotorFallDown::InstanceCount()==1 && !MotorSinkAway::InstanceCount());
        Trace(m->mHeading,m->mAngle,m->mSpeed,m->mUprooted);
    }
    void Sink() {
        auto* m=dynamic_cast<MotorSinkAway*>(entity.mMotion.get());
        Check(m && !MotorFallDown::InstanceCount() && MotorSinkAway::InstanceCount()==1);
        Trace(0,0,m->mSpeed,false);
    }
};
} // namespace motorlua

int main(int argc,char** argv) {
    return motorlua::Cases<motorlua::Native>(argc,argv);
}

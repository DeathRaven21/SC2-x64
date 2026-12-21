#include "../src/moho/Entity.h"
#include "../src/moho/EntityAnimationLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "ornamentlua_fixture.h"
#include "float_fixture.h"
extern "C" {
#include <lua.h>
}

namespace ornamentlua {
using namespace Moho;
struct Native {
    struct Rules final : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
        RMeshBlueprint mesh{"mesh",this};
        RMeshBlueprint* FindMesh(const RResId& id) override {
            return Resolve(id.mName)?&mesh:nullptr;
        }
    } rules;
    ScriptState vm;
    Sim sim;
    Entity actor{&sim};
    lua_State* L=vm.Get();

    static void Setup() {
        Entity::RegisterReflection();
    }
    static void Done() {}
    void Script(const std::string& script) {
        if (vm.Run(script.c_str(),"@ornamentlua")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    Native() {
        sim.mLua=L;
        sim.mRules=&rules;
        CScriptObject::Register(L);
        LuaInitGroups groups;
        EntityLuaBindings entities(groups);
        EntityAnimationLuaBindings animations(groups);
        auto* form=groups.sim.First();
        for (int i=0;i<4;++i) form=form->Next();
        for (int i=0;i<2;++i,form=form->Next())
            std::printf("%s [%s] [%s]\n",form->Name(),form->Category(),form->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Script("actor={}");
        lua_getglobal(L,"actor");
        Check(actor.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Script(script);
    }
    void Show() {
        std::printf("dirty%u ",!actor.mDirty.Empty());
        actor.mDirty.Unlink();
        Check(sim.mDirty.Empty());
        for (auto& item:actor.mVariable.mOrnaments) {
            Check(item.mMesh==&rules.mesh);
            Describe(item.mId,item.mBone,floats::Bits(item.mScale),floats::Bits(item.mUnknown2C),
                     U(item.mUnknown30)|(U(item.mUnknown31)<<8));
        }
    }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string value=lua_tostring(L,-1);
        lua_pop(L,1);
        return value;
    }
};
} // namespace ornamentlua

int main(int argc,char** argv) { return ornamentlua::Run<ornamentlua::Native>(argc,argv); }

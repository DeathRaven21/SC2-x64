#include "ai_brain_lua.h"
#include "unitspawnlua_fixture.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitSpawnLua.h"

namespace unitspawnlua {
using namespace aibrain64;
struct Native : SimSpawnService {
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    Catalog rules;
    RUnitBlueprint bp{"scaffold",&rules};
    CAiBrain owner;
    Army army{owner,&sim};
    Unit created;
    int calls=0;
    Native() {
        sim.mRules=&rules;
        sim.mSpawn=this;
        sim.mArmies={&army};
        rules.reply=&bp;
        army.mConstant.mArmyName="ARMY_1";
        army.SetIgnoreUnitCap(true);
        LuaInitGroups groups;
        UnitSpawnLuaBindings bindings(groups,&sim);
        Unit::RegisterReflection();
        gpg::SER_RunHelpers();
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Run(vm,init);
        Check(created.CScriptObject::Attach(Global(L,"created")));
        lua_settop(L,0);
    }
    Unit* ConstructUnit(const SUnitCreationData& c) override {
        ++calls;
        Check(c.mBlueprint==&bp && c.mArmy==&army && !c.mBuilder);
        if (c.mData.State()) {
            Check(c.mData.Push());
            lua_getglobal(L,"data");
            Check(lua_rawequal(L,-1,-2));
            lua_pop(L,2);
        }
        Show(rules.lookup,&c.mPose,c.mFlag24,c.mFlag25,c.mMode,c.mFlag30,!!c.mData.State());
        return &created;
    }
    void RunCase(const std::string& code) {
        calls=0;
        Run(vm,code);
        Check(calls==2);
    }
};
} // namespace unitspawnlua

int main(int argc,char** argv) { return unitspawnlua::Cases<unitspawnlua::Native>(argc,argv); }

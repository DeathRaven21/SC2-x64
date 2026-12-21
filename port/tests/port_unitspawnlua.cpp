#include "ai_brain_lua.h"
#include "unitspawnlua_fixture.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitAttachment.h"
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
    Unit created,parent;
    int calls=0;
    bool fail=false;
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
        Check(parent.CScriptObject::Attach(Global(L,"parent")));
        parent.mConstant.mBlueprint=&bp;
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
        return fail ? nullptr:&created;
    }
    void Missing() {
        rules.reply=nullptr;
        Run(vm,"missing()");
        Check(!calls);
        rules.reply=&bp;
        fail=true;
        Run(vm,"missing()");
        Check(calls==2);
        fail=false;
    }
    void RunCase(const std::string& code,int n) {
        calls=0;
        bp.mSizeY=float(n%10)*.75f;
        parent.mVariable.mTransform28={{.5f,.5f,-.5f,.5f},{3.f,float(n),-4.f}};
        parent.mPendingCoords={{1.f,0,0,0},{5.f,8.f,float(n)}};
        parent.mActor=n%7==4 ? nullptr:std::make_unique<CAniActor>();
        created.mActor=n%7==5 ? nullptr:std::make_unique<CAniActor>();
        Run(vm,code);
        Check(calls==5);
        if (n%7!=4 && n%7!=5) {
            Check(created.mParent.Get()==&parent);
            std::printf(" %d %d",created.mParentBone,created.mBone);
            Check(DetachUnit(created,parent));
        }
    }
};
} // namespace unitspawnlua

int main(int argc,char** argv) { return unitspawnlua::Cases<unitspawnlua::Native>(argc,argv); }

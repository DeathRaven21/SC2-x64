#include "attackerlua_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiAttackerLua.h"
#include "../src/moho/AiTargetLua.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/LuaVectors.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/Unit.h"
#include "../src/moho/Sim.h"
#include "../src/moho/WeaponBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace attacklua {
using namespace Moho;
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    ScriptState vm;
    lua_State* L=vm.Get();
    RWeaponBlueprint bp{"test",&spec};
    STIMap map{16,16};
    Sim sim;
    Unit owner{&sim};
    Entity victim{&sim};
    CAiAttackerImpl actor;
    CUnitCommandQueue queue{&owner};
    std::unique_ptr<UnitWeapon> slot=std::make_unique<UnitWeapon>();
    Native() {
        CScriptObject::Register(L);
        lua_settop(L,0);
        RegisterLuaVectors(L);
        LuaInitGroups groups;
        AiTargetLuaBindings targetBindings(groups);
        AiAttackerLuaBindings actorBindings(groups);
        for (auto* f=groups.sim.First();f;f=f->Next()) Binding(f->Name(),f->Category(),f->Help());
        groups.core.Apply(L);groups.sim.Apply(L);
        lua_settop(L,0);
        RunScript(setup);
        Attach(owner,"owner");Attach(victim,"victim");Attach(actor,"attacker");
        sim.mMap=&map;
        owner.mAttacker=&actor;actor.mUnit=&owner;owner.mCommandQueue=&queue;
        bp.mMinRadius=1;bp.mMaxRadius=6;bp.mMaxHeightDiff=1;bp.mTrackingRadius=1.5f;
        slot->InitializeAim(owner,bp,nullptr,0);
    }
    void Attach(CScriptObject& object,const char* name) {
        lua_getglobal(L,name);
        Check(object.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    void RunScript(const std::string& s) {
        if (vm.Run(s,"@attackerlua")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    void Errors() {
        RunScript("dead={}");
        { Entity expired;Attach(expired,"dead"); }
        RunScript("result='' probe=moho.CAiAttackerImpl_methods.GetUnit "
                  "bad(probe,{}) bad(probe,victim) bad(probe,dead)");
        lua_getglobal(L,"result");
        std::printf("[%s]\n",lua_tostring(L,-1));
        lua_pop(L,1);
    }
    void Step(const Sample& s) {
        actor.mEvent=EAiAttackerEvent(7);
        RunScript(s.CallScript("change"));
        auto& w=*slot;
        if (s.Armed()) actor.mWeapons.push_back(std::move(slot));
        actor.mPrimary=s.Primary()?&w:nullptr;
        w.mIndex=s.Index();w.mEnabled=s.Bit(2);
        bp.mManualFire=s.Bit(3);bp.mSlavedToBody=s.Bit(4);owner.mVariable.mUnknown114=s.Bit(5);
        w.mAttributes.mMaxRadius=s.Radius();w.mAttributes.mMaxRadiusSq=s.Radius()*s.Radius();
        w.mFlags7C=s.Bit(6)?127:0;
        w.mTarget.mType=s.Bit(7)?2:0;w.mTarget.mPosition={3,0,5};
        RunScript(s.CallScript("query"));
        lua_getglobal(L,"result");
        Show(lua_tostring(L,-1),U(actor.mDesired.mType),U(actor.mEvent),
             owner.mBuildTarget.Get()==&victim,owner.mUnknown9B2);
        lua_pop(L,1);
        if (s.Armed()) {
            slot=std::move(actor.mWeapons.front());
            actor.mWeapons.clear();
        }
        actor.mPrimary=nullptr;
        owner.mBuildTarget.Set(nullptr);owner.mUnknown9B2=false;
    }
};
} // namespace attacklua

int main(int argc,char** argv) {
    return attacklua::Run<attacklua::Native>(argc>1 ? std::atoi(argv[1]) : 512);
}

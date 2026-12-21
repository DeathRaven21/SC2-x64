#include "damagehit_fixture.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/Damage.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitLifecycle.h"
extern "C" {
#include <lua.h>
}

namespace damagehit {
using namespace Moho;
struct Army final : SimArmy {
    CArmyStats stats;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return &stats; }
    void Print() {
        for (U i=0;i<4;++i) {
            auto* item=stats.GetItem(paths[i],false);
            U value=0;
            if (item && i<2) value=U(item->mValue.load());
            if (item && i>=2 && !item->mByBlueprint.empty())
                value=Bits(item->mByBlueprint.begin()->second);
            floats::Print(value);
        }
    }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Army armies[2];
    Sim sim;
    Unit units[2];
    Entity other;
    Projectile shot;
    Entity* entities[5]{units,units+1,&other,&shot,nullptr};
    Native() {
        sim.mLua=L;
        CScriptObject::Register(L);
        Check(!vm.Run(setup,"@setup"));
        for (U i=0;i<4;++i) {
            lua_getglobal(L,names[i]);
            Check(entities[i]->CScriptObject::Attach(LuaObject(L,-1)));
            lua_settop(L,0);
            entities[i]->mConstant.mEntity.value=0x610050+i;
        }
        for (U i=0;i<2;++i) armies[i].mConstant.mIndex=4+i;
    }
    ~Native() {
        // The compact image omits the C++ runtime unwinder. Exercise
        // protected Lua error recovery separately in the native build.
        Check(!vm.Run("local function fail() error('damage') end; target.OnDamageBy=fail;"
                      "target.OnGetDamageAbsorption=fail; target.OnDamage=fail","@fail"));
        CDamage d(sim);
        lua_settop(L,0);
        d.mTarget.Set(&units[1]);
        d.mInstigator.Set(&units[0]);
        units[0].mArmy=&armies[0];
        d.mAmount=5;
        Check(d.Absorption(units[1])==0 && d.Deal(sim) && !lua_gettop(L));
    }
    void Step(const Sample& s) {
        CDamage d(sim);
        lua_settop(L,0);
        for (U i=0;i<4;++i) entities[i]->mArmy=(s.flags>>i)&1 ? armies+(i&1):nullptr;
        units[1].EnsureLifecycle().mArmor["Armor"]=s.scale;
        shot.mLauncher.Set(s.launcher==3 ? nullptr:entities[s.launcher]);
        Check(!vm.Run(s.script,"@step"));
        d.mTarget.Set(entities[s.target]);d.mInstigator.Set(entities[s.source]);
        d.mAmount=s.amount;d.mDamageSelf=s.self;d.mType=s.type;
        d.mVector={1.25f,-2,3};
        floats::Print(UnitArmorMultiplier(units[1],d.mType));
        floats::Print(d.Absorption(*d.mTarget.Get()));
        floats::Print(U(d.Deal(sim)));
        for (auto& army:armies) army.Print();
        lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));
        lua_pop(L,1);
        Check(!lua_gettop(L));
    }
};
} // namespace damagehit
int main(int argc,char** argv) { return damagehit::Cases<damagehit::Native>(argc,argv); }

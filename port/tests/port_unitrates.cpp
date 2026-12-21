#include "unitrates_fixture.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitEconomyLua.h"
#include "gpg/Archive.h"
extern "C" {
#include <lua.h>
}

namespace rates {
using namespace Moho;
struct Army final : SimArmy {
    CEconomy economy;
    CArmyStats* GetStats() override { std::abort(); }
    Sim* GetSim() const override { std::abort(); }
    CEconomy* GetEconomy() override { return &economy; }
    CAiBrain* GetBrain() const override { std::abort(); }
};
struct Native {
    struct Catalog final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } catalog;
    RUnitBlueprint bp{"live",&catalog};
    LuaInitGroups groups;
    UnitEconomyBindings methods{groups};
    ScriptState vm;
    lua_State* L=vm.Get();
    Army army;
    Unit u;
    Native() {
        CScriptObject::Register(L);
        gpg::SER_RunHelpers();
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Check(UnitMethods().Get(L).Push());
        lua_setglobal(L,"unit_methods");
        Check(!vm.Run(setup,"@production"));
        lua_getglobal(L,"actor");
        Check(u.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        {
            Unit transient;
            lua_newtable(L);
            Check(transient.CScriptObject::Attach(LuaObject(L,-1)));
            lua_setglobal(L,"expired");
        }
        Check(!vm.Run("assert(not pcall(unit_methods.SetConsumptionActive,expired,true))\n"
                      "assert(not pcall(unit_methods.SetProductionActive,expired,false))\n"
                      "assert(not pcall(unit_methods.SetBuildRate,{},1))\n"
                      "assert(not pcall(unit_methods.SetBuildCostMultiplier,actor,nil,3))","@invalid"));
        u.mArmy=&army;u.mConstant.mBlueprint=&bp;u.GetAttributes().mBlueprint=&bp;
    }
    void Step(const Sample& d) {
        auto& flags=u.mUnitVariable.mUnknown20;
        std::memcpy(&flags,d.flags,sizeof flags);
        auto& values=u.GetAttributes().mValues;
        bp.mEconomy.mRepairRate=d.defaults[0];bp.mBuild.mRepairScanRadius=d.defaults[1];
        bp.mBuild.mMaxRepairDistance=d.defaults[2];bp.mEconomy.mMaxCaptureDistance=d.defaults[3];
        Check(!vm.Run(d.command.c_str(),"@rates"));
        Print(U(flags));Print(U(flags>>32));
        for (U j=9;j<=23;++j) Print(Bits(values[j]));
        auto& request=*u.mEconomy.mRequest;
        for (U j=0;j<3;++j) {
            Print(Bits(request.mRequested[j]));request.mAvailable[j]=d.amount;
        }
        UpdateUnitEconomy(u);
        Print(Bits(u.mEconomy.mConsumptionFraction));
        Check(!vm.Run("trace()","@trace"));
        for (U j=16;j<=19;++j) Print(Bits(values[j]));
        lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));lua_settop(L,0);
    }
};
} // namespace rates

int main(int argc,char** argv) { return rates::Cases<rates::Native>(argc,argv); }

#include "unit_economy_fixture.h"
#include "../src/moho/Unit.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UnitBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace unitecon {
using namespace Moho;
struct Catalog final : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Army final : SimArmy {
    CEconomy economy;
    CArmyStats* GetStats() override { std::abort(); }
    Sim* GetSim() const override { std::abort(); }
    CEconomy* GetEconomy() override { Show(0xe0);return &economy; }
    CAiBrain* GetBrain() const override { std::abort(); }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Catalog catalog;
    RUnitBlueprint bp{"producer",&catalog};
    Army army;
    CEconomy& economy=army.economy;
    CEconRequest prior{economy,{}};
    Unit unit;
    UnitEconomy& state=unit.mEconomy;
    Native() {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@production"));
        lua_getglobal(L,"actor");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        unit.mConstant.mBlueprint=&bp;unit.mArmy=&army;
    }
    void Prepare(const Values& v) {
        unit.mVariable.mUnknown114=!v.built;
        unit.mVariable.mUnknown115=!v.live;
        bp.mEconomy.mNaturalProducer=v.natural;
        for (U j=0;j<5;++j) unit.GetAttributes().mValues[9+j]=v.rates[j];
        bp.mEconomy.mStorageEnergy=v.storage[0];bp.mEconomy.mStorageMass=v.storage[1];
    }
    void Supply(const Values& v) {
        Check(state.mRequest!=nullptr);
        for (int i=0;i<3;++i) state.mRequest->mAvailable[i]=v.available[i];
    }
    void Consumption(bool on) { SetUnitConsumption(unit,on); }
    void Production(bool on) { SetUnitProduction(unit,on); }
    void Tick() { UpdateUnitEconomy(unit); }
    static void Value(const SEconValue& v) {
        for (int i=0;i<3;++i) Show(Bits(v[i]));
    }
    void Trace() {
        auto* request=state.mRequest.get();
        auto* storage=state.mStorage.get();
        auto& head=economy.mRequests;
        Check(prior.mPrev==&head && head.mNext==&prior);
        if (request) Check(head.mPrev==request && request->mPrev==&prior &&
                           prior.mNext==request && request->mNext==&head);
        else Check(prior.mNext==&head);
        Show(state.mConsumptionActive);Show(state.mProductionActive);Show(Bits(state.mConsumptionFraction));
        Show(request!=nullptr);Show(storage!=nullptr);
        if (request) { Value(request->mRequested);Value(request->mAvailable); }
        if (storage) Value(storage->Get());
        for (auto& v:unit.mUnitVariable.mEconomy) Value(v);
        Value(economy.mGiven);Value(economy.mRecorded);
        for (auto v:economy.mTotals.mTotals) { Show(U(v));Show(U(v>>32)); }
        Check(!lua_gettop(L));
    }
    void Release() {
        state.mStorage.reset();
        for (auto v:economy.mTotals.mTotals) Check(v==0);
        state.mRequest.reset();
        prior.Unlink();
        Check(economy.mRequests.Empty());
        lua_getglobal(L,"result");std::printf(" %s",lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace unitecon

int main(int argc,char** argv) {
    return unitecon::Cases<unitecon::Native>(argc,argv);
}

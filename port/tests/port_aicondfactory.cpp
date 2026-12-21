#include "skirm_demand.h"
#include "aicondfactory_fixture.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishConditions.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace aicondfactory {
using namespace Moho;
struct Native : demand::Native {
    ScriptState vm;
    CAiBrain brain;
    RAiSkirmishItemBlueprint item{"item",this};
    RAiSkirmishEngineerBlueprint engineer{"engineer",this};
    RAiSkirmishArchetypeBlueprint plan{"plan",this};
    AiSkirmishStrategicManager strategy{brain,army.sim,plan};
    AiConstructionUtility construction{army.sim};
    AiSkirmishBase base;
    AiSkirmishConditionStatus status;
    std::string factoryId;
    RUnitBlueprint* FindUnit(const RResId& id) override {
        if (id.mName!=factoryId) return demand::Native::FindUnit(id);
        trace+=id.mName+",";
        return &factory;
    }
    explicit Native(Sample s) : demand::Native(demand::Trial{s.n}) {
        army.sim.mLua=vm.Get();
        army.sim.mConstruction=&construction;
        army.mVariable.mFaction=int(s.Faction());
        brain.mSim=&army.sim;
        brain.mArmy=&army;
        brain.mCommandSpending=&strategy;
        strategy.mBases["home"]=&base;
        base.mResources=manager.get();
        engineer.mUnitToBuild="factory";
        if (s.HasTemplate()) construction.mTemplates["factory"]=&factory;
        for (U i=0;i<3;++i) construction.mBuildingTypeToId.push_back({{"factory",s.Id(i)}});
        factoryId=s.Id(s.Faction());
        factory.mEconomy.mEnergyValue=4.f;
        factory.mEconomy.mMassValue=5.f;
        for (auto r:{ECON_ENERGY,ECON_MASS}) {
            auto& budget=*strategy.mResources;
            budget.Credit(s.Credit(0,r),ESKIRMISHRES_Slush,r);
            manager->Credit(s.Credit(1,r),ESKIRMISHRES_Slush,r);
            budget.mBudgets.at(r)->mDemand=s.Demand(r);
            budget.mBudgets.at(r)->mProduction=s.Production(r);
        }
        units[0].mVariable.mUnknown115=s.Dead();
        auto& installed=units[0].mUnitVariable.mUpgrades;
        installed.resize(4);
        for (U i=0;i<4;++i) installed[i]={s.Active(i),upgrades[i]};
        status.mItem=s.Engineer() ? &engineer:&item;
        status.mBase="home";
        status.mSpec.mConditionStringOne=s.Upgrade();
        status.mSpec.mConditionFloat=s.Threshold();
    }
    ~Native() { brain.mCommandSpending=nullptr; }
    bool CheckRule(U k,Sample s) {
        status.mType=status.mSpec.mConditionType=ESkirmishConditionType(k);
        return status.Evaluate(brain,s.Builder() ? units:nullptr);
    }
};
} // namespace aicondfactory
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aicondfactory::Cases<aicondfactory::Native>(argc,argv);
}

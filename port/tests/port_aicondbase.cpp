#include "ai_brain_lua.h"
#include "aicondbase_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishConditions.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace aicondbase {
using namespace aibrain64;
struct Native {
    Trial t;
    ScriptState vm;
    Catalog rules;
    Sim sim;
    CAiBrain brain;
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    RAiSkirmishItemBlueprint item{"item",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    AiSkirmishResourceManager resources{sim};
    RUnitBlueprint bp[5]{{"a",&rules},{"b",&rules},{"c",&rules},{"d",&rules},{"e",&rules}};
    RUnitBlueprint target{"target",&rules};
    Unit units[5];
    AiSkirmishBase base;
    AiSkirmishConditionStatus status;
    explicit Native(Trial trial) : t(trial) {
        sim.mLua=vm.Get();
        sim.mRules=&rules;
        brain.mSim=&sim;
        brain.mCommandSpending=&strategy;
        strategy.mBases["initial"]=&base;
        base.mResources=&resources;
        auto& state=*base.mState;
        state.mUnitCounts={{"a",3},{"b",2},{"alpha",1},{"extraLongUnitIdentifier",5}};
        state.mMassPoints.resize(t.Points());
        state.mMassBuilt=t.Built();state.mMassAllied=t.Allied();
        state.mEngineerCount=t.Engineers();state.mEngineerLimit=t.Limit();
        item.mSkirmishResourceType=t.Bit(4) ? ESKIRMISHRES_Defense:ESKIRMISHRES_Slush;
        rules.reply=t.n%9 ? &target:nullptr;
        target.mEconomy.mEnergyValue=4;target.mEconomy.mMassValue=5;
        for (U j=0;j<2;++j) for (auto r:{ECON_ENERGY,ECON_MASS}) {
            auto& b=j ? resources:*strategy.mResources;
            b.AddType(ESKIRMISHRES_Defense,r,0,-1);
            b.AddType(ESKIRMISHRES_LandUnits,r,0,-1);
            for (auto key:{ESKIRMISHRES_Defense,ESKIRMISHRES_LandUnits,ESKIRMISHRES_Slush})
                b.Credit(t.Stored(j,r,key),key,r);
            b.mBudgets.at(r)->mDemand=t.Demand(r);
            b.mBudgets.at(r)->mProduction=t.Production(r);
        }
        status.mItem=&item;
        auto& rule=status.mSpec;
        rule.mConditionIntegerOne=t.Integer();
        rule.mConditionBool=t.Bit(0);
        rule.mConditionFloat=t.Threshold();
        rule.mConditionCategoryStringOne=t.n%11 ? "factory":"";
        rule.mConditionCategoryStringTwo=t.n%13 ? "factory2":"";
        rule.mConditionCategoryOne.mHelper.mRules=rule.mConditionCategoryTwo.mHelper.mRules=&rules;
        for (U i=0;i<5;++i) {
            auto& u=units[i];
            bp[i].mBlueprintOrdinal=30+i;
            u.mConstant.mBlueprint=bp+i;
            u.GetAttributes().mValues[21]=.5f;u.GetAttributes().mValues[22]=1.5f;
            u.mVariable.mUnknown115=t.Dead(i);
            u.mConstant.mEntity.value=i+1;
            if (i<t.Factories()) state.mFactories->mUnits.Insert(&u);
            if (t.Includes(0,i)) rule.mConditionCategoryOne.mSet.Add(30+i);
            if (t.Includes(1,i)) rule.mConditionCategoryTwo.mSet.Add(30+i);
        }
    }
    ~Native() { brain.mCommandSpending=nullptr; }
    bool CheckRule(int k) {
        status.mType=status.mSpec.mConditionType=ESkirmishConditionType(k);
        status.mBase=t.Base(k);
        status.mSpec.mConditionStringOne=t.Name(k);
        auto result=status.Evaluate(brain,t.Bit(1) ? &units[0]:nullptr);
        Check(!lua_gettop(vm.Get()));
        return result;
    }
};
} // namespace aicondbase

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aicondbase::Cases<aicondbase::Native>(argc,argv);
}

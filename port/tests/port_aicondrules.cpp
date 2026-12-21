#include "ai_brain_lua.h"
#include "aicondrules_fixture.h"
#include "../src/moho/AiSkirmishConditions.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace aicondrules {
using namespace aibrain64;
struct Native {
    Catalog rules;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    CEconomy economy;
    AiSkirmishGlobalUtility global{sim};
    RAiSkirmishArchetypeBlueprint plan{"strategy",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    RUnitBlueprint target{"target",&rules},source{"builder",&rules};
    EntityDB db;
    Unit unit;
    AiSkirmishConditionStatus status;

    Native() {
        sim.mSkirmish=&global;
        sim.mRules=&rules;
        sim.mEntities=&db;
        brain.mCommandSpending=&strategy;
        army.economy=&economy;
        army.mConstant.mIndex=0;
        army.mResearch[0].mName="target";
        unit.mArmy=&army;
        unit.mSim=&sim;
        unit.mConstant.mBlueprint=&source;
        unit.mConstant.mEntity.value=42;
        Check(db.Index(unit));
        target.mBlueprintOrdinal=45;
        target.mEconomy.mEnergyValue=2;
        target.mEconomy.mMassValue=3;
        source.mBlueprintOrdinal=34;
        status.mSpec.mConditionStringOne="target";
        army.stats.GetItem("Units_Active")->mByBlueprint.emplace(&source,1.75f);
        army.stats.GetItem("Units_BeingBuilt")->mByBlueprint.emplace(&source,.75f);
    }
    ~Native() {
        db.Unindex(unit);
        brain.mCommandSpending=nullptr;
    }
    void Make(EntityCategory& set,unsigned ordinal,bool include) {
        set=EntityCategory{};
        set.mHelper.mRules=&rules;
        if (include) set.mSet.Add(ordinal);
    }
    void Prepare(Trial t) {
        auto& rule=status.mSpec;
        rule.mConditionIntegerOne=t.Integer();
        rule.mConditionBool=t.Flag(0);
        rule.mConditionFloat=t.Threshold();
        rule.mConditionCategoryStringOne=t.Category() ? "builder":"";
        Make(rule.mConditionCategoryOne,34,t.Flag(1));
        Make(army.mVariable.mCategories[1],45,!t.Flag(6));
        Make(unit.GetAttributes().mCategory,45,t.Flag(5));
        Make(source.mEconomy.mBuildable,45,t.Flag(2));
        rules.reply=t.Hit() ? &target:nullptr;
        strategy.mDifficulty=t.Difficulty();strategy.mNeedRadar=t.Flag(3);
        global.mLandMap=t.Flag(1);global.mAmphibiousMap=t.Flag(2);
        global.mResearchRequired=t.Flag(3);global.mFogOfWar=t.Flag(4);
        army.mVariable.mFaction=t.Faction();
        army.mVariable.mUnknown16C=t.Ticks();
        army.mResearch.at(0).mFlags=t.Flag(2) ? 2:0;
        army.SetUnitCap(t.Cap());
        source.mGeneral.mCapCost=t.Used();
        economy.mTotals.mValues[0]={t.Energy(),t.Mass()};
        unit.mVariable.mUnknown115=!t.Alive();
        unit.GetAttributes().mValues[21]=t.EnergyFactor();
        unit.GetAttributes().mValues[22]=t.MassFactor();
    }
    bool Evaluate(int kind,Trial t) {
        status.mType=status.mSpec.mConditionType=ESkirmishConditionType(kind);
        status.mResult=true;
        bool value=status.Evaluate(brain,t.HasUnit() ? &unit:nullptr);
        Check(value==status.mResult);
        return value;
    }
};
} // namespace aicondrules
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aicondrules::Cases<aicondrules::Native>(argc,argv);
}

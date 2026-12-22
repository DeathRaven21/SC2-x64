#include "ai_brain_lua.h"
#include "aicondarea_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishConditions.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace aicondarea {
using namespace aibrain64;
gpg::Vector3 V(Point p) { return {p.x,p.y,p.z}; }
struct Rules : Catalog {
    RAiSkirmishArchetypeBlueprint* replyPlan=nullptr;
    RAiSkirmishArchetypeBlueprint* FindSkirmishArchetype(const RResId& id) override {
        std::printf("[%s]",id.mName.c_str());
        return replyPlan;
    }
    EntityCategory ParseCategory(const char* text) override {
        Check(!std::strcmp(text,"STRUCTURE"));
        EntityCategory result;
        result.mHelper.mRules=this;
        for (U i=0;i<N;i+=2) result.mSet.Add(i+32);
        return result;
    }
};
struct Native {
    Rules rules;
    Sim sim;
    CAiBrain brain,other;
    Army army{brain,&sim},enemy{other,&sim};
    CAiReconDBImpl recon;
    ReconBlip blips[N];
    SpatialDB db{64,64};
    STIMap terrain{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{terrain,mask,mask,&db};
    EntityDB entities;
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    AiSkirmishBase base;
    CPlatoon pool;
    CSquad* squad;
    std::unique_ptr<RUnitBlueprint> bp[N];
    Unit units[N];
    std::unique_ptr<SpatialEntry> entries[N];
    AiSkirmishConditionStatus status;
    Native() {
        Trial t{};
        sim.mRules=&rules;
        sim.mOccupancy=&space;
        sim.mEntities=&entities;
        brain.mCommandSpending=&strategy;
        strategy.mBases["main"]=&base;
        status.mBase="main";
        auto& rule=status.mSpec;
        rule.mConditionCategoryOne.mHelper.mRules=rule.mConditionCategoryTwo.mHelper.mRules=&rules;
        army.mConstant.mIndex=0;enemy.mConstant.mIndex=1;
        army.mVariable.mSets[2].Add(1);
        army.mRecon=&recon;
        pool.mUniqueName="ArmyPool";
        pool.mSim=&sim;
        squad=&pool.AddSquad(SQUADCLASS_Unassigned,"");
        army.mPlatoons.push_back(&pool);
        for (U i=0;i<N;++i) {
            auto& u=units[i];
            u.mConstant.mEntity.value=t.Id(i);
            u.mArmy=t.Enemy(i) ? &enemy:&army;
            bp[i]=std::make_unique<RUnitBlueprint>(std::to_string(i),&rules);
            bp[i]->mBlueprintOrdinal=32+i;
            bp[i]->mEconomy.mMassValue=t.Mass(i);
            u.mConstant.mBlueprint=bp[i].get();
            squad->Insert(&u);
            entries[i]=std::make_unique<SpatialEntry>(db,0x100,&u);
            if (i%3!=1) rule.mConditionCategoryOne.mSet.Add(32+i);
            if (i%2) rule.mConditionCategoryTwo.mSet.Add(32+i);
        }
    }
    ~Native() {
        army.mPlatoons.clear();
        brain.mCommandSpending=nullptr;
    }
    void Select(const char* name,bool found) {
        rules.replyPlan=found ? &plan:nullptr;
        strategy.SetArchetype(name);
        Check(strategy.mArchetype==rules.replyPlan);
    }
    U Structures(Trial t,U army) {
        return floats::Bits(strategy.ArmyStructureMass(V(t.Center()),t.Radius(),army));
    }
    void Prepare(Trial t) {
        auto& rule=status.mSpec;
        rule.mConditionIntegerOne=t.First();rule.mConditionIntegerTwo=t.Second();
        rule.mConditionBool=t.Complete();rule.mConditionFloat=t.Threshold();
        rule.mConditionCategoryStringOne=t.n%13 ? "one":"";
        rule.mConditionCategoryStringTwo=t.n%9 ? "two":"";
        base.mPosition=V(t.Center());
        base.mState->mRadius=t.Radius();
        squad->mClass=t.n%17 ? SQUADCLASS_Unassigned:SQUADCLASS_Attack;
        recon.mBlips.clear();
        for (U i=0;i<N;++i) {
            auto& u=units[i];
            u.mVariable.mUnknown114=t.Building(i);
            u.mVariable.mUnknown115=t.Dead(i);
            u.mUnknown1A1=t.Destroyed(i);
            u.mVariable.mUnknown64=t.Building(i) ? .75f:1.f;
            u.mUnitVariable.mUnknown20=t.Excluded(i) ? 1ll<<54:0;
            auto p=t.Position(i);
            auto b=Bounds(p);
            u.mVariable.mTransform28.position=V(p);
            entries[i]->Update({V(b.lo),V(b.hi)});
            if (t.Visible(i)) recon.mBlips.emplace(t.Id(i),blips+i);
        }
    }
    bool Evaluate(int k,Trial trial) {
        status.mType=status.mSpec.mConditionType=ESkirmishConditionType(k);
        return status.Evaluate(brain,trial.n%7 ? units:nullptr);
    }
};
} // namespace aicondarea
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aicondarea::Cases<aicondarea::Native>(argc,argv);
}

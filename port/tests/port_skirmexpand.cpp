#include "skirm_expansion.h"
#include "skirmexpand_fixture.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/Unit.h"
#include "../src/moho/EntityDB.h"

namespace expansion {
struct ExpandData : Data {
    RAiSkirmishBaseBlueprint preset{"base",this};
    EntityCategory transports;
    RAiSkirmishBaseBlueprint* FindSkirmishBase(const RResId& name) override {
        for (U j=0;j<3;++j) if (!_stricmp(name.mName.c_str(),labels[j])) {
            preset.mMaxEngineers=4+j;
            preset.mMinMassPercentFull=.125f*j;
            return &preset;
        }
        std::abort();
    }
    const EntityCategory& LookupCategory(const char* key) const override {
        if (!std::strcmp(key,"TRANSPORTATION")) return transports;
        return Data::LookupCategory(key);
    }
};
struct ExpandNative : Native {
    Plan trial;
    ExpandData rules;
    AiSkirmishGlobalUtility global{sim};
    SpatialDB spatial{side,side};
    gpg::BitArray2D mask{side,side};
    BuildOccupancy space{terrain,mask,mask,&spatial};
    RUnitBlueprint bp{"transport",&rules};
    Unit transport;
    CPlatoon pool;
    CRandomStream rng;
    explicit ExpandNative(Plan t) : Native(t),trial(t) {
        sim.mRules=&rules;
        sim.mOccupancy=&space;
        sim.mTick=t.Tick();
        sim.mRandom=&rng;
        sim.mSkirmish=&global;
        sim.mWaterChecks=t.Water();
        rng.mTwister.Seed(t.Seed());
        game.other.mCommandSpending=&first;
        third.mCommandSpending=&second;
        strategy.mExpansionCount=t.Count();
        strategy.mClearExpansionPosition=V(t.Target());
        game.enemy.mVariable.mUnknown16C=ally.mVariable.mUnknown16C=90;
        game.army.mVariable.mUnknown16C=t.NoRush() ? 1:0;
        for (U mode:{1,4}) if (t.Blocked(mode)) paths.regions[mode]=nullptr;
        plan.mExpansionBases.assign(labels,labels+3);
        if (t.Transport()) rules.transports.mSet.Add(55);
        bp.mBlueprintOrdinal=55;
        transport.mConstant.mBlueprint=&bp;
        transport.mVariable.mUnknown114=t.Unfinished();
        pool.mUniqueName="armyPool";
        auto* squad=new CSquad;
        squad->Insert(&transport);
        pool.mSquads.InsertRange(pool.mSquads.end(),&squad,&squad+1);
        if (t.Pool()) game.army.mPlatoons.push_back(&pool);
    }
    ~ExpandNative() {
        game.army.mPlatoons.clear();
        strategy.mBases.clear();
        strategy.mOwnedBases.clear();
    }
    void Start() {
        spec.mResponseType=ESKIRMISHRESPONSE_StartResourceExpansionBase;
        action.Apply();
    }
    U Request(U j) { return global.ScheduleExpansion(*sim.mArmies[j]); }
    void Process(U tick,bool active,U step) {
        sim.mTick=tick;
        if (step) game.army.mVariable.mUnknown16C=0;
        global.mActive=active;
        global.ProcessExpansion();
    }
    void ShowState() {
        Value(global.mLastExpansionTick);
        Value(global.mExpansionQueue.size());
        for (auto* a:global.mExpansionQueue)
            for (U j=0;j<3;++j) if (a==sim.mArmies[j]) Value(j);
        Value(strategy.mExpansionCount); Value(rng.mTwister.mIndex); Value(strategy.mEvents->mEvents.size());
        for (auto* b:our) Value(b->mState->mActive);
        Print(strategy.mClearExpansionPosition);
    }
    void ShowBases() {
        for (U i=trial.Count();i<strategy.mExpansionCount;++i) {
            auto* b=strategy.FindBase(("NewBase"+std::to_string(i)).c_str());
            Check(b && b->mState->mBlueprint==&rules.preset);
            Print(b->mPosition);
            auto& s=*b->mState;
            Value(s.mEngineerLimit); Value(Bits(s.mMassTarget)); Value(s.mNeedEngineer); Value(Bits(s.mRadius));
            Value(s.mMassPoints.size());
            for (auto r:{ECON_ENERGY,ECON_MASS}) {
                auto& budget=*b->mResources->mBudgets.at(r);
                for (auto* m:{&budget.mStored,&budget.mPercent,&budget.mCaps}) {
                    Value(m->size());
                    for (const auto& [type,value]:*m) { Value(type); Value(Bits(value)); }
                }
            }
        }
    }
};
} // namespace expansion

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return expansion::ExpandCases<expansion::ExpandNative>(argc,argv);
}

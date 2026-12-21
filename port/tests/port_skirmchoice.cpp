#include "ai_brain_lua.h"
#include "skirmchoice_fixture.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"
#include <windows.h>

namespace skirmchoice {
using namespace aibrain64;
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Action final : AiSkirmishItemActions {
    Trial trial{};
    U index=0;
    Unit* unit=nullptr;
    bool CanApply(Unit& u) override {
        Check(&u==unit);
        Value(100+index);
        return trial.Eligible(index);
    }
    void Apply(Unit&,CAiBrain&) override { std::abort(); }
};
struct Native final : AiSkirmishBase {
    Catalog catalog;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    RAiSkirmishArchetypeBlueprint plan{"plan",&catalog};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    CRandomStream rng;
    Unit unit;
    Trial trial{};
    Action actions[N];
    AiSkirmishItem items[N];
    std::unique_ptr<RAiSkirmishItemBlueprint> bp[N];
    void UnitIdle(Unit&) override { std::abort(); }
    Native() {
        sim.mRandom=&rng;
        army.mConstant.mIndex=3;
        brain.mCommandSpending=&strategy;
        mState->mBrain=mState->mEngineers->mBrain=mState->mFactories->mBrain=&brain;
        for (U j=0;j<N;++j) {
            actions[j].unit=&unit;actions[j].index=j;
            items[j].mBrain=&brain;
            items[j].mName="item"+std::to_string(j);
            items[j].mActions=&actions[j];
            mState->mEngineers->mItems.push_back(items+j);
            mState->mFactories->mItems.push_back(items+j);
        }
        brain.mSkirmish->mConditions=std::make_unique<AiSkirmishConditions>();
        brain.mSkirmish->mConditions->mBrain=&brain;
        auto& cache=brain.GetSkirmishConditions()->mEntries;
        for (U j=0;j<4;++j) {
            auto& entry=cache.emplace_back(std::make_unique<AiSkirmishConditionStatus>());
            entry->mType=ESkirmishConditionType(j*7);
        }
        cache[2]->mOnDemand=true;
        cache[2]->mEvaluate=[&](CAiBrain& self,Unit* u) {
            Check(&self==&brain && u==&unit);
            return trial.Dynamic();
        };
    }
    ~Native() { brain.mCommandSpending=nullptr; }
    void Prepare(Trial t) {
        trial=t;
        rng.mTwister.Seed(t.Seed());
        sim.mTick=int(t.Tick());
        strategy.mStartupTarget=2;strategy.mStartupCount=t.i%4;
        strategy.mSharedInstances["pool"]=t.i%5;
        for (U j=0;j<4;++j) brain.GetSkirmishConditions()->mEntries[j]->mResult=t.Cached(j);
        for (U j=0;j<N;++j) {
            if (t.Engineer(j)) {
                auto e=std::make_unique<RAiSkirmishEngineerBlueprint>("eng",&catalog);
                e->mStartupItem=t.Startup(j);
                bp[j]=std::move(e);
            } else bp[j]=std::make_unique<RAiSkirmishFactoryBlueprint>("factory",&catalog);
            auto& b=*bp[j];
            b.mSharedInstanceCount=j%2 ? "pool":"other";
            b.mAnnounceFail=t.Announce(j);
            b.mInstanceCount=t.Limit(j);b.mMaxInstanceCount=t.Maximum(j);
            auto& item=items[j];
            item.mBlueprint=&b;
            item.mPriority=t.Priority(j);
            item.mShared=t.Shared(j);
            item.mValid=false;
            item.mCount=(t.i+j)%3;item.mStarts=(t.i+3*j)%4;
            item.mConditions.clear();
            for (U g=0;g<t.Groups(j);++g) {
                item.mConditions.push_back({t.Index(g,0)});
                if (!g) item.mConditions.back().push_back(t.Index(g,1));
            }
            actions[j].trial=t;
        }
    }
    void Test(U j) {
        bool valid=items[j].ConditionsMet(unit);
        Check(valid==items[j].mValid);Value(valid);
    }
    void Pick(bool factory) {
        auto* p=factory ? mState->mFactories->Pick(unit):mState->mEngineers->Pick(unit);
        Value(p ? U(p-items):N);Value(rng.mTwister.mIndex);
    }
    void Undo(U j) {
        unit.mSkirmishItem=j<N ? items+j:nullptr;
        UndoItemStart(unit);
        Value(strategy.mStartupCount);
        if (j<N) Value(items[j].mStarts);
    }
};
} // namespace skirmchoice
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::SKIRMISH_RegisterEnums();
    skirmchoice::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    return skirmchoice::Cases<skirmchoice::Native>(argc,argv);
}

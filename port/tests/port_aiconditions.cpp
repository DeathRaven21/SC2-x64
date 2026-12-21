#include "ai_brain_lua.h"
#include "aiconditions_fixture.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include <windows.h>

namespace aiconditions {
using namespace aibrain64;
struct Native : Host {
    Trial t;
    U tick=0;
    CTaskStage stage;
    Vm game{*this};
    AiSkirmishGlobalUtility utility{sim};

    void SetUp(CAiBrain& brain,const char* name) {
        brain.mTaskStages[4]=&stage;
        Run(game.vm,std::string("start(")+name+")");
        auto* a=brain.GetSkirmishConditions();
        Check(a && a->mBrain==&brain && a->mThread && !a->mOwned);
        Check(a->mPeriod==50 && !a->mNextCached);
        for (U j=0;j<Count;++j) {
            auto& p=a->mEntries.emplace_back(std::make_unique<AiSkirmishConditionStatus>());
            p->mType=ESkirmishConditionType(t.Type(j));
            p->mEvaluate=[this,j,&brain](CAiBrain& b,Unit* u) {
                Check(&brain==&b && !u);
                return t.Probe(j,&brain==&game.other,tick);
            };
        }
        if (&brain==&game.self) for (U j=0;j<t.Size();++j) a->mCached.push_back(Count-1-j);
        a->mQueries={4,7,20,3};a->mQueries.resize(t.QueryCount());
        a->mPeriod=t.Period();a->mNextCached=t.First();a->mNextQuery=t.i%7;
    }
    explicit Native(Trial trial) : t(trial) {
        if (!t.i) {
            game.Describe("StartSkirmishConditions","StartSkirmishConditions",true);
            for (int i=-2;i<71;++i) Value(AiSkirmishConditionStatus::OnDemand(ESkirmishConditionType(i)));
        }
        game.Initialize(script);
        SetUp(game.self,"brain");
        if (t.Second()) SetUp(game.other,"other");
        sim.mArmies.clear();
        for (U j=0;j<t.Armies();++j)
            sim.mArmies.push_back(t.i%6==1 || j!=1 ? &game.enemy:&game.army);
        utility.mConditionArmy=t.i%9;
        Value(TaskInstanceCount());Value(TaskThreadInstanceCount());
    }
    void Step(U i) {
        tick=i;
        stage.Tick();
        utility.mActive=i%4!=2;
        utility.UpdateArmies();
        Value(game.self.GetSkirmishConditions()->mNextCached);
        Value(game.self.GetSkirmishConditions()->mNextQuery);
        if (t.Second()) Value(game.other.GetSkirmishConditions()->mNextQuery);
        Value(utility.mConditionArmy);
    }
    void Finish() {
        if (t.i%2) stage.DestroyThreads();
        for (auto* brain:{&game.self,&game.other}) {
            brain->mSkirmish->mConditions.reset();
            brain->mTaskStages[4]=nullptr;
        }
        stage.DestroyThreads();
        Check(!TaskInstanceCount() && !TaskThreadInstanceCount());
    }
};
} // namespace aiconditions
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    {
        Moho::AiSkirmishConditions empty;
        aibrain64::Check(empty.mPeriod==50 && !empty.mNextCached && !empty.mNextQuery);
        aibrain64::Check(!empty.mThread && empty.mEntries.empty() && empty.mCached.empty() && empty.mQueries.empty());
    }
    return aiconditions::Cases<aiconditions::Native>(argc,argv);
}

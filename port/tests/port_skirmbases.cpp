#include "ai_brain_lua.h"
#include "skirmbases_fixture.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "gpg/Log.h"
#include "../src/moho/GameSort.h"
#include <windows.h>

namespace skirmbases {
using namespace aibrain64;
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Data : Catalog {
    EntityCategory empty;
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return empty;
    }
};
struct Action : AiSkirmishItemActions {
    unsigned index=0;
    CAiBrain* owner=nullptr;
    bool CanApply(Unit&) override { std::abort(); }
    void Apply(Unit&,CAiBrain&) override { std::abort(); }
    void Form(CAiBrain& brain) override { Check(&brain==owner);Value(index+0x400); }
};
struct Native : Host {
    Trial t;
    Vm game{*this};
    Data data;
    CSimResources deposits;
    AiMarkerUtility markers{&sim};
    CTaskStage stage;
    RAiSkirmishArchetypeBlueprint plan{"plan",&data};
    RAiSkirmishFormBlueprint form{"form",&data};
    AiSkirmishItem items[limit];
    Action actions[limit];
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    explicit Native(Trial trial) : t(trial) {
        if (!t.i) game.Describe("GetSkirmishBase","AddSkirmishBase",true);
        game.Initialize(init);
        sim.mRules=&data;
        sim.mLua=game.L;
        sim.mResources=&deposits;
        sim.mGraphs=&markers;
        game.self.mCommandSpending=&strategy;
        game.self.mTaskStages[4]=&stage;
        if (t.i%3) markers.Add(MARKERTYPE_NavalArea,{16,7,38},"bay");
        if (t.i%4) markers.Add(MARKERTYPE_NavalArea,{35,-4,65},"coast");
        Run(game.vm,"setup("+std::to_string(t.i)+")");
        std::printf("%s ",Result(game.vm).c_str());
        Value(strategy.mBases.size());
    }
    ~Native() {
        if (t.i%2) stage.DestroyThreads();
        strategy.mBases.clear();
        strategy.mOwnedBases.clear();
        stage.DestroyThreads();
        game.self.mCommandSpending=nullptr;
        game.self.mTaskStages[4]=nullptr;
    }
    void Describe(const char* name) {
        auto* b=strategy.FindBase(name);
        Check(b && b->Table().State()==game.L);
        auto& s=*b->mState;
        Check(s.mBrain==&game.self && s.mName==name);
        Value(s.mActive); Value(s.mNaval); Value(Bits(b->mIncomeWeight)); Value(Bits(s.mMassTarget));
        Value(s.mUnitCounts.size()); Value(s.mMassPoints.size()); Value(s.mMassBuilt); Value(s.mMassAllied);
        Value(s.mEngineerCount); Value(s.mEngineerLimit);
        Value(Bits(b->mPosition.x)); Value(Bits(b->mPosition.y)); Value(Bits(b->mPosition.z));
        Value(Bits(s.mRadius)); Value(s.mNeedEngineer); Value(s.mPositionSlots.size());
        AiSkirmishManager* jobs[]{s.mFactories.get(),s.mEngineers.get(),s.mFormations.get()};
        for (auto* job:jobs) {
            Check(job->mBrain==&game.self && job->mThread && !job->mOwned && job->mBaseName==name);
            Value(job->mEnabled); Value(job->mSort); Value(job->mUnknown2e); Value(job->mPeriod); Value(job->mNext);
            Value(job->Execute());
        }
        Value(Bits(s.mFormations->mUnknown54)); Value(b->mResources->mBudgets.size());
    }
    void Work() {
        auto& job=*strategy.FindBase("INITIAL")->mState->mFormations;
        form.mInstanceCount=1;
        for (U j=0;j<t.Count();++j) {
            auto& item=items[j];
            actions[j].index=j;
            actions[j].owner=&game.self;
            item.mActions=actions+j;
            item.mBrain=&game.self;
            item.mBlueprint=&form;
            item.mPriority=t.Priority(j);
            item.mCount=t.Blocked(j);
            job.mItems.push_back(&item);
        }
        auto forced=job.mItems;
        GameSort(forced.begin(),forced.end(),0,[](auto* a,auto* b) { return a->mPriority>b->mPriority; });
        for (auto* item:forced) Value(U(item-items));
        job.SetEnabled(t.i%2);
        job.SetPeriod(t.Period());
        Value(job.mEnabled);
        for (U j=0;j<18;++j) {
            Value(job.Execute()); Value(job.mNext); Value(job.mSort);
        }
        for (auto* item:job.mItems) Value(U(item-items));
        stage.Tick();
    }
};
} // namespace skirmbases

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    skirmbases::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    Moho::AiSkirmishManager empty;
    aibrain64::Check(!empty.mThread && !empty.mBrain && empty.mPeriod==50 && empty.Execute()==50);
    return skirmbases::Cases<skirmbases::Native>(argc,argv);
}

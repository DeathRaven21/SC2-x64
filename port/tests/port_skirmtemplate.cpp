#include "ai_brain_lua.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include <windows.h>
#include "skirmtemplate_fixture.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/AiConstructionUtility.h"
#include "gpg/Log.h"

namespace skirmtemplate {
using namespace aibrain64;
struct Log : gpg::LogTarget {
    void OnMessage(int,const std::string& message,const std::vector<std::string>&,int) override {
        std::puts(message.c_str());
    }
};
struct Data : Catalog {
    EntityCategory empty;
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"MASSEXTRACTION"));
        return empty;
    }
    RAiSkirmishBaseBlueprint* spec=nullptr;
    BlueprintIndex<RAiSkirmishEngineerBlueprint> engineers;
    BlueprintIndex<RAiSkirmishFactoryBlueprint> factories;
    BlueprintIndex<RAiSkirmishFormBlueprint> forms;
    RAiSkirmishBaseBlueprint* FindSkirmishBase(const RResId& name) override {
        Check(name.mName=="ai/preset-long-name");
        return spec;
    }
    const BlueprintIndex<RAiSkirmishEngineerBlueprint>* SkirmishEngineers() const override { return &engineers; }
    const BlueprintIndex<RAiSkirmishFactoryBlueprint>* SkirmishFactories() const override { return &factories; }
    const BlueprintIndex<RAiSkirmishFormBlueprint>* SkirmishForms() const override { return &forms; }
};
struct Native : Host {
    Data data;
    std::unique_ptr<RAiSkirmishItemBlueprint> items[N];
    std::unique_ptr<RUnitBlueprint> buildings[3];
    RAiSkirmishBaseBlueprint spec{"preset",&data};
    RAiSkirmishArchetypeBlueprint plan{"plan",&data};
    CTaskStage stage;
    Vm game{*this};
    CRandomStream rng;
    CSimResources deposits;
    AiMarkerUtility markers{&sim};
    AiConstructionUtility templates{sim};
    AiSkirmishGlobalUtility utility{sim};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    AiSkirmishBase* active=nullptr;
    AiSkirmishManager* jobs[3]{};

    explicit Native(Trial t) {
        game.Initialize("brain={} other={}");
        sim.mRules=&data;
        sim.mLua=game.L;
        sim.mGraphs=&markers;
        sim.mResources=&deposits;
        sim.mSkirmish=&utility;
        sim.mConstruction=&templates;
        sim.mRandom=&rng;
        utility.mResearchRequired=t.Research();
        rng.mTwister.Seed(t.Seed());
        game.self.mTaskStages[4]=&stage;
        game.self.mCommandSpending=&strategy;
        game.self.StartSkirmishConditions();
        strategy.mDifficulty=t.Difficulty();
        strategy.mStartupTarget=t.TargetCount();
        strategy.mSharedInstances["shared"]=t.SharedCount();
        active=strategy.AddBase(baseId,{64,3,72},60);
        jobs[0]=active->mState->mEngineers.get();
        jobs[1]=active->mState->mFactories.get();
        jobs[2]=active->mState->mFormations.get();
        for (U j=0;j<3;++j) {
            buildings[j]=std::make_unique<RUnitBlueprint>(types[j],&data);
            templates.mTemplates[types[j]]=buildings[j].get();
            unsigned ordinal=42+31*j;
            buildings[j]->mBlueprintOrdinal=ordinal;
            if (t.Allowed(j)) game.army.mVariable.mCategories[0].mSet.Add(ordinal);
            jobs[j]->mSort=false;
        }
        if (t.Found()) data.spec=&spec;
        spec.mListItems=t.List();
        spec.mMaxEngineers=t.Limit();
        spec.mMinMassPercentFull=t.Target();
        spec.mBaseItemGroups.assign(groups,groups+t.Count());
        for (U j=0;j<N;++j) {
            auto key=t.Key(j);
            if (j%3==0) {
                auto item=std::make_unique<RAiSkirmishEngineerBlueprint>(t.Name(j),&data);
                item->mStartupItem=t.IsStartup(j);
                item->mUnitToBuild=t.Build(j);
                data.engineers[key]=item.get();
                items[j]=std::move(item);
            } else if (j%3==1) {
                auto item=std::make_unique<RAiSkirmishFactoryBlueprint>(t.Name(j),&data);
                data.factories[key]=item.get();
                items[j]=std::move(item);
            } else {
                auto item=std::make_unique<RAiSkirmishFormBlueprint>(t.Name(j),&data);
                data.forms[key]=item.get();
                items[j]=std::move(item);
            }
            auto& item=*items[j];
            item.mSharedInstanceCount=t.Shared(j);
            item.mBasePriority=t.Priority(j);
            item.mInstanceCount=t.Instances(j);
            item.mMinDifficultyLevel=t.Required(j);
            for (U k=0;k<t.Kinds(j);++k) item.mItemGroups.emplace_back(t.KeyGroup(j,k));
            for (U k=0;k<t.Conditions(j);++k) {
                auto& group=item.mConditions.emplace_back();
                for (U q=k%2;q<2;++q) {
                    auto& rule=group.emplace_back();
                    rule.mConditionType=SKIRMISHCONDITION_ResearchRequired;
                    rule.mConditionBool=q;
                }
            }
        }
    }
    ~Native() {
        game.self.mCommandSpending=nullptr;
        game.self.mTaskStages[4]=nullptr;
        stage.DestroyThreads();
    }
    void Apply(bool startup) { active->ApplyTemplate(path,startup); }
    void ShowBase() {
        auto& s=*active->mState;
        Value(s.mBlueprint==&spec);Value(s.mEngineerLimit);Value(Bits(s.mMassTarget));
        Value(strategy.mStartupTarget);Value(game.self.GetSkirmishConditions()->mEntries.size());
        for (auto* job:jobs) Check(job->mOwnedItems.size()==job->mItems.size());
    }
    void ShowManager(U i) {
        auto& job=*jobs[i];
        Value(job.mSort);Value(job.mItems.size());
        for (auto* item:job.mItems) {
            Check(item->mBrain==&game.self);
            Check((i==0 && dynamic_cast<AiSkirmishEngineerItem*>(item)) ||
                  (i==1 && dynamic_cast<AiSkirmishFactoryItem*>(item)) ||
                  (i==2 && dynamic_cast<AiSkirmishFormItem*>(item)));
            std::printf("[%s %s]",item->mName.c_str(),item->mBaseName.c_str());
            Value(item->mPriority);Value(item->mValid+(unsigned(item->mShared)<<8));
            for (auto& group:item->mConditions) {
                Value(group.size());
                for (auto id:group) Value(id);
            }
            Value(item->mCount); Value(item->mStarts);
        }
        auto* selected=job.Pick();
        U j=0;
        while (j<N && (!selected || selected->mBlueprint!=items[j].get())) ++j;
        Check(!selected || j!=N);
        Value(j); Value(rng.mTwister.mIndex);
    }
};
} // namespace skirmtemplate

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    skirmtemplate::Log logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    return skirmtemplate::Cases<skirmtemplate::Native>(argc,argv);
}

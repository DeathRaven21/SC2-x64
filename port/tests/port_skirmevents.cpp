#include "ai_brain_lua.h"
#include "influence_host.h"
#include "skirmevents_fixture.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace skirmevents {
using namespace aibrain64;
struct Data : Catalog {
    BlueprintIndex<RAiSkirmishResponseBlueprint> responses;
    const BlueprintIndex<RAiSkirmishResponseBlueprint>* SkirmishResponses() const override { return &responses; }
    EntityCategory ParseCategory(const char* key) override {
        Check(!std::strcmp(key,"LAND"));
        EntityCategory c;
        c.mHelper.mRules=this;
        c.mSet.Add(37);
        return c;
    }
};
struct Native : Host {
    Trial trial;
    Vm game{*this};
    Data data;
    STIMap terrain{128,128};
    influence::Map inf;
    CTaskStage stage;
    RUnitBlueprint bp{"troop",&data};
    Unit troop;
    ReconBlip blip;
    RAiSkirmishArchetypeBlueprint plan{"plan",&data};
    RAiSkirmishResponseBlueprint one{"one",&data},two{"two",&data};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    AiSkirmishEventManager& events=*strategy.mEvents;

    explicit Native(Trial t) : trial(t) {
        if (!t.n) game.Describe("AddAllSkirmishEvents","AddAllSkirmishEvents",true);
        game.Initialize(init);
        sim.mRules=&data;
        sim.mLua=game.L;
        sim.mMap=&terrain;
        sim.mArmies.resize(4);
        game.army.mConstant.mIndex=0;
        game.self.mCommandSpending=&strategy;
        game.self.mTaskStages[4]=&stage;
        game.army.mVariable.mSets[1].Add(1);
        for (U j:{2,3}) game.army.mVariable.mSets[2].Add(j);
        inf.Init(sim,game.army);
        for (auto r:{ECON_ENERGY,ECON_MASS}) {
            strategy.mResources->AddType(ESKIRMISHRES_Slush,r,1,0);
            strategy.mResources->Credit(t.Funds(),ESKIRMISHRES_Slush,r);
        }
        troop.mConstant.mBlueprint=&bp;
        troop.mArmy=&game.enemy;
        blip.mSource.Set(&troop);
        blip.mPerArmy.resize(1);
        AiSkirmishEvent fresh;
        Check(!fresh.mCategory.mHelper.mRules && fresh.mResponses.empty());
        Value(fresh.mSpec.mEventType); Value(fresh.mSpec.mRepeatType); Value(fresh.mSpec.mMinimum);
        AiSkirmishEventManager empty;
        Check(!empty.mThread && empty.mEvents.empty() && empty.mResponses.empty() && empty.mRepeat.empty());
        events.Start(game.self);
        Check(events.mThread && !events.mOwned && events.mBrain==&game.self);
        Value(events.mEvents.size());
        Value(events.mPeriod);
        Value(events.Execute());
        events.mPeriod=t.Period();
        for (U i=0;i<2;++i) {
            auto& entry=i ? two:one;
            entry.mResponseType=ESkirmishResponseType(6); // no action in this event-only fixture
            entry.mResponseCountMaximum=t.Maximum(i);
            for (U j=i ? t.Split():0;j<(i ? t.Count():t.Split());++j) {
                auto& spec=entry.mEvents.emplace_back();
                spec.mEventType=ESkirmishEventType(t.Kind(j));
                spec.mRepeatType=ESKirmishEventRepeatType(t.Repeat(j));
                spec.mEventStrings={"wrong","key"};
                spec.mCategoryString=t.HasCategory(j) ? "LAND":"";
                spec.mNumRings=0;
                spec.mThreatValue=t.Threat(j);
                spec.mThreatType=EThreatType(0);
                spec.mAlliance=EAlliance(2);
                spec.mResType=t.Resource(j);
                spec.mMinimum=t.Minimum(j);
            }
        }
        data.responses={{"two",&two},{"one",&one}};
        Run(game.vm,"brain:AddAllSkirmishEvents()");
        if (t.n%7==3) events.Add(two);
    }
    ~Native() {
        stage.DestroyThreads();
        Check(!events.mThread);
        game.self.mCommandSpending=nullptr;
        game.army.mInfluenceMap=nullptr;
        game.self.mTaskStages[4]=nullptr;
    }
    void Signal(U step) {
        bp.mBlueprintOrdinal=trial.Ordinal(step);
        game.enemy.mConstant.mIndex=trial.Army(step);
        blip.mPerArmy[0].mFlags=trial.Flags(step);
        inf.ScoresAt(0,2).observed[0]=trial.Score(step);
        if (step%3==0) events.BaseMassExtractorsFull();
        if (step%3==1) events.BaseDestroyed();
        if (step%3==2) events.BaseUnableToExpand();
        events.EnemyUnitSighting(blip);
        if (step%2==0) events.UnitCompleted(troop);
        if (step%2==1) events.UnitDestroyed(troop);
        if (step%4==1) events.EnemyDamageTaken(troop);
        if (step%4==0) events.ResearchUnlocked("key");
    }
    int Tick() { return events.Execute(); }
    void Dump() {
        Value(events.mNextEvent); Value(events.mElapsed);
        Value(events.mRepeat.size());
        for (auto* e:events.mRepeat) Value(e->mSpec.mEventType);
        Value(events.mResponses.size());
        for (const auto& r:events.mResponses) {
            Check(r->mBrain==&game.self);
            Value(r->mBlueprint==&one); Value(r->mExhausted); Value(r->mCount);
            Value(r->mEvents.size());
            for (auto* e:r->mEvents) {
                Check(e->mResponses.size()==1 && e->mResponses[0]==r.get());
                Value(e->mSpec.mEventType); Value(e->mSpec.mRepeatType);
                Value(e->mCategory.mSet.Contains(37)); Value(e->mCount); Value(e->mTriggered);
            }
        }
        Check(lua_gettop(game.L)==0);
    }
};
} // namespace skirmevents

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return skirmevents::Cases<skirmevents::Native>(argc,argv);
}

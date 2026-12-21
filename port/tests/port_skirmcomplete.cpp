#include "ai_brain_lua.h"
#include "skirmcomplete_fixture.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"
#include <windows.h>

namespace completion {
using namespace aibrain64;
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Data : Catalog {
    RUnitBlueprint bp[3]{{"one",this},{"two",this},{"three",this}};
    EntityCategory defense=Set(5);
    RBlueprint* AtOrdinal(int n) const override {
        Check(n==44);
        return const_cast<RUnitBlueprint*>(bp+1);
    }
    RUnitBlueprint* FindUnit(const RResId& name) override {
        Check(name.mName=="two");
        return bp+1;
    }
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"DEFENSE"));
        return defense;
    }
    EntityCategory Set(U mask) {
        EntityCategory cat;
        cat.mHelper.mRules=this;
        for (U j=0;j<3;++j) if ((mask>>j)&1) cat.mSet.Add(Ordinals[j]);
        return cat;
    }
    EntityCategory ParseCategory(const char* key) override {
        if (!std::strcmp(key,"MASSPRODUCTION, ENERGYPRODUCTION, FACTORY")) return Set(3);
        if (!std::strcmp(key,"FACTORY")) return Set(2);
        Check(!std::strcmp(key,"UPGRADEMODULE, ENGINEER"));
        return Set(0);
    }
};
struct Response final : AiSkirmishResponse {
    U id=0;
    void Apply() override {
        Value(id);
        Value(mCount);
        Value(mExhausted);
    }
};
struct Base final : AiSkirmishBase {
    void UnitIdle(Unit&) override { std::abort(); }
};
struct Native : Host {
    Data data;
    Vm game{*this};
    RAiSkirmishArchetypeBlueprint plan{"plan",&data};
    RAiSkirmishResponseBlueprint responseBP[2]{{"new",&data},{"bye",&data}};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    AiSkirmishResourceManager local{sim};
    Base base;
    Unit units[3];
    AiSkirmishDefensivePoint points[2];
    Response responses[2];
    AiSkirmishEvent events[3];
    Native() {
        game.Describe("StrategicManagerUnitComplete","StrategicManagerUnitComplete",true);
        game.Initialize(Init);
        sim.mRules=&data;
        game.self.mCommandSpending=&strategy;
        game.army.mVariable.mCategories[1]=data.Set(2);
        points[1].mPosition={25,-1234,0};
        strategy.mDefensivePoints={points,points+1};
        base.mResources=&local;
        for (U j=0;j<3;++j) {
            auto& bp=data.bp[j];
            bp.mBlueprintOrdinal=Ordinals[j];
            bp.mEconomy.mBuildTime=80;
            bp.mEconomy.mEnergyValue=100;
            bp.mEconomy.mMassValue=20;
            bp.mEconomy.mBuildable=data.Set(2);
            auto& u=units[j];
            Check(u.CScriptObject::Attach(Global(game.L,Names[j])));
            u.mConstant.mEntity={skirmres::Id(j)};
            u.mConstant.mBlueprint=&bp;
            u.mArmy=&game.army;
            u.mSim=&sim;
            auto& attrs=u.GetAttributes().mValues;
            attrs[11]=j+2; attrs[12]=2*j+1;
            attrs[14]=j+1; attrs[21]=.5f; attrs[22]=.75f;
            events[j].mCategory=data.Set(j==0 ? 3:5);
            events[j].mResponses={responses+(j==1)};
            strategy.mEvents->mEvents[ESkirmishEventType(j)]={events+j};
        }
        events[2].mSpec.mEventStrings={"Tier1","Tier2","Tier2"};
        for (U j=0;j<2;++j) {
            responses[j].id=0x1001+j;
            responses[j].mBlueprint=responseBP+j;
            responses[j].mEvents={events+j};
            if (j==0) responses[j].mEvents.push_back(events+2);
        }
    }
    ~Native() { game.self.mCommandSpending=nullptr; }
    void Prepare(U i) {
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.mVariable.mTransform28.position={X(i,j),600,0};
            u.mSkirmishBase=((i+j)&1) ? &base:nullptr;
            data.bp[j].mPhysics.mMotionType=((i>>j)&1) ? RULEUMT_Air:RULEUMT_None;
            events[j].mTriggered=false;
            events[j].mCount=0;
            events[j].mSpec.mMinimum=(i+j)%3+1;
            strategy.mResources->Reserve(u,3,4,ESKIRMISHRES_Slush);
            if (u.mSkirmishBase) local.Reserve(u,3,4,ESKIRMISHRES_Slush);
        }
        for (U j=0;j<2;++j) {
            responses[j].mCount=0;
            responses[j].mExhausted=false;
            responseBP[j].mResponseCountMaximum=(i+j)%3;
            responseBP[j].mAnnounceResponse=i%13==0;
        }
    }
    void Complete(U j) { Run(game.vm,"complete("+std::string(Names[j])+")"); }
    void Destroy(U j) { strategy.UnitDestroyed(units[j]); }
    void Unlock(const char* key) { strategy.RecordResearch(key); }
    void Dump() {
        for (auto& e:events) { Value(e.mTriggered);Value(e.mCount); }
        for (auto& r:responses) { Value(r.mExhausted);Value(r.mCount); }
        for (auto& p:points) {
            Value(p.mOccupied);Value(U(p.mDefenses.size()));
            for (auto& u:units) Value(p.Count(u));
        }
        auto& global=*strategy.mResources;
        Value(U(global.mReservations.size())); Value(U(local.mReservations.size()));
        Value(U(global.mFactories.mMembers.size()));
        Value(U(global.mProducers.mMembers.size()));
        for (auto key:{ECON_ENERGY,ECON_MASS}) {
            auto& b=*global.mBudgets.at(key);
            Value(Bits(b.mDemand));Value(Bits(b.mProduction));
        }
    }
};
} // namespace completion

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    completion::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    return completion::Cases<completion::Native>(argc,argv);
}

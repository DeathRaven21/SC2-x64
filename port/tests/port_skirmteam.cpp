#include "ai_brain_lua.h"
#include "skirmteam_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace skirmteam {
using namespace aibrain64;
struct Base final : AiSkirmishBase {
    void UnitIdle(Unit&) override { std::abort(); }
};
struct Response final : AiSkirmishResponse {
    U index=0;
    void Apply() override { Value(100+index); }
};
struct Native {
    Catalog data;
    Sim sim;
    CAiBrain brains[Armies];
    std::unique_ptr<Army> armies[Armies];
    RAiSkirmishArchetypeBlueprint plan{"plan",&data};
    RAiSkirmishResponseBlueprint responseBP{"response",&data};
    RUnitBlueprint bp{"attacker",&data};
    Unit attacker;
    AiSkirmishTeamManager team;
    Base bases[Armies];
    Response response[Armies];
    AiSkirmishEvent event[Armies];
    std::unique_ptr<AiSkirmishStrategicManager> strategies[Armies];
    Native() {
        attacker.mConstant.mBlueprint=&bp;
        for (U j=0;j<Armies;++j) {
            armies[j]=std::make_unique<Army>(brains[j],&sim);
            sim.mArmies.push_back(armies[j].get());
            strategies[j]=std::make_unique<AiSkirmishStrategicManager>(brains[j],sim,plan);
            auto& strategy=*strategies[j];
            strategy.mBases["base"]=bases+j;
            strategy.mTeam=&team;
            strategy.mEvents->mEvents[ESKIRMISHEVENT_EnemyDamageTaken]={event+j};
            event[j].mResponses={response+j};
            response[j].index=j;
            response[j].mBlueprint=&responseBP;
            response[j].mEvents={event+j};
        }
    }
    ~Native() { for (auto& brain:brains) brain.mCommandSpending=nullptr; }
    void Prepare(Trial t) {
        team.mArmies.clear();
        for (U j=0;j<t.Count();++j) team.mArmies.push_back(t.At(j));
        for (U j=0;j<Armies;++j) {
            armies[j]->mVariable.mUnknown160=!t.Active(j);
            brains[j].mCommandSpending=t.HasStrategy(j) ? strategies[j].get():nullptr;
            bases[j].mPosition.x=t.X(j);
            auto& e=event[j];
            e.mCategory=EntityCategory{};
            for (U k=0;k<Armies;++k) if ((t.Mask(j)>>k)&1) e.mCategory.mSet.Add(Ordinals[k]);
            e.mTriggered=response[j].mExhausted=false;
            e.mCount=response[j].mCount=0;
            e.mSpec.mMinimum=(t.i+j)%4;
            responseBP.mResponseCountMaximum=t.i%3;
        }
    }
    void Query(float x) { Value(team.TeammateHasBase(*armies[0],{x,0,0})); }
    void Damage(U ordinal) {
        bp.mBlueprintOrdinal=ordinal;
        strategies[0]->EnemyDamageTaken(attacker);
    }
    void Dump() {
        for (U j=0;j<Armies;++j) {
            Value(event[j].mTriggered);Value(event[j].mCount);Value(response[j].mExhausted);Value(response[j].mCount);
        }
    }
};
} // namespace skirmteam
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    skirmteam::Native f;
    f.team.mArmies={70,91};
    aibrain64::Check(!f.team.TeammateHasBase(*f.armies[0],{0,0,0}));
    return skirmteam::Cases<skirmteam::Native>(argc,argv);
}

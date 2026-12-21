#include "ai_brain_lua.h"
#include "influence_host.h"
#include "teamselect_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/IntelGrid.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include <windows.h>

namespace teamselect {
using namespace aibrain64;
struct Native : influence::Map {
    Trial t;
    Catalog rules;
    Sim sim;
    STIMap terrain{64,64};
    CAiBrain brains[count];
    std::unique_ptr<Army> armies[count];
    RAiSkirmishArchetypeBlueprint bp{"plan",&rules};
    AiSkirmishStrategicManager strategy;
    AiSkirmishTeamManager team;
    CAiReconDBImpl recon;

    explicit Native(Trial trial) : t(trial),strategy(brains[t.Self()],sim,bp) {
        sim.mMap=&terrain;
        for (U j=0;j<count;++j) {
            auto& a=armies[j];
            a=std::make_unique<Army>(brains[j],&sim);
            sim.mArmies.push_back(a.get());
            a->mConstant.mIndex=j;
            a->mVariable.mPersonality=t.Human(j)?"Human":"AI";
            a->mVariable.mPoint164={t.X(j),t.Z(j)};
        }
        auto* caller=armies[t.Self()].get();
        for (U j=0;j<count;++j) {
            if (t.Ally(j)) caller->mVariable.mSets[ALLIANCE_Ally].Add(j);
            if (t.Neutral(j)) caller->mVariable.mSets[ALLIANCE_Neutral].Add(j);
        }
        brains[t.Self()].mCommandSpending=&strategy;
        strategy.mTargetPreference=ESkirmishTargPref(t.Weak());
        Init(sim,*caller);
    }
    void Begin() {
        team.Initialize(*armies[t.Self()]);
        for (auto i:team.mArmies) Show(i);
        Show(team.mLeader);Show(team.mTarget);
        team.mTarget=t.InitialTarget();
    }
    void Set(U j,bool dead,S score) {
        armies[j]->mVariable.mUnknown160=dead;
        ScoresAt(0,j).observed[0]=score;
    }
    void Tick(U step) {
        recon.mGrids[0]=(step&1)?std::make_shared<CIntelGrid>(terrain,2):nullptr;
        IAiReconDB& base=recon;
        base.SetFogOfWar((step+t.i)%3!=0);
        Show(base.FogOfWar());Show(recon.mFogOfWar);
        team.SelectTarget(*armies[t.Self()]);
        team.SelectLeader(*armies[t.Self()]);
        Show(team.mLeader);Show(team.mTarget);
        for (auto& value:team.mTargets) {
            Show(value.army->mConstant.mIndex);Show(unsigned(value.threat)&65535);
            Show(Bits(value.distance));Show(Bits(value.score));
        }
        for (auto& b:brains) Show(b.mCurrentEnemy ? b.mCurrentEnemy->mConstant.mIndex:~0u);
    }
};
} // namespace teamselect

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return teamselect::Run<teamselect::Native>(argc,argv);
}

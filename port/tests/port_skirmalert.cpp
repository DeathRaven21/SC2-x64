#include "ai_brain_lua.h"
#include "influence_host.h"
#include "skirmalert_fixture.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/SkirmishBlueprint.h"
#include <windows.h>

namespace skirmalert {
using namespace aibrain64;
struct Native : influence::Map {
    Catalog rules;
    Sim sim;
    STIMap terrain{side,side};
    CAiBrain brain;
    Army army{brain,&sim};
    RAiSkirmishArchetypeBlueprint bp{"plan",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,bp};
    AiSkirmishTeamManager team;
    AiSkirmishBase bases[3];
    explicit Native(Trial t) {
        sim.mMap=&terrain;
        sim.mArmies.resize(4);
        sim.mArmies[1]=&army;
        army.mConstant.mIndex=1;
        for (unsigned i=0;i<4;++i)
            army.mVariable.mSets[i<2?ALLIANCE_Ally:ALLIANCE_Enemy].Add(i);
        Init(sim,army);
        strategy.mTeam=&team;
        for (U j=0;j<t.Count();++j) {
            bases[j].mState->mActive=t.Active(j);
            bases[j].mPosition=Position(t.Base(j));
            strategy.mBases[names[j]]=&bases[j];
        }
    }
    void Alert(U tick,Point p,float priority,float magnitude,U air) {
        sim.mTick=int(tick);
        team.ReportThreat(army,Position(p),priority,magnitude,air);
    }
    void Prune(U tick) {
        sim.mTick=int(tick);
        team.PruneThreats(army);
    }
    void Survey() {
        strategy.SurveyThreats();
        U digest[4]{};
        sim.mSync.Final(digest);
        for (auto v:digest) Show(v);
    }
    void Print() {
        Show(team.mAlerts.size());
        for (auto& a:team.mAlerts) {
            Show(a.army);Show(Bits(a.position.x));Show(Bits(a.position.y));Show(Bits(a.position.z));
            Show(a.expiry);Show(Bits(a.priority));Show(Bits(a.magnitude));Show(a.air);
        }
    }
    void Sort(const std::vector<Sample>& samples,Point origin,int budget) {
        std::vector<ThreatSample> in;
        for (auto s:samples) in.push_back({Position(s.position),s.value,EThreatType(s.type)});
        strategy.SortThreats(in,Position(origin),budget);
        for (auto& s:in) Show(s.mThreat);
    }
};
} // namespace skirmalert

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return skirmalert::Run<skirmalert::Native>(argc,argv);
}

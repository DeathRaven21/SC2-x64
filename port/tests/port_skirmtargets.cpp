#include "ai_brain_lua.h"
#include "skirmtargets_fixture.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include <windows.h>

namespace attack {
using namespace aibrain64;
struct Native {
    Catalog rules;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    AiSkirmishTeamManager team;
    void AlertSnapshot(TrialData q) {
        sim.mTick=q.Tick();
        team.mAlerts.clear();
        for (int j=0;j<q.Alerts();++j) {
            auto p=q.Spot(j);
            team.mAlerts.push_back({U(j),{p.x,p.y,p.z},q.Expiry(j),q.Priority(j),q.Threat(j),U(j%2)});
        }
        auto alerts=team.Threats(army);
        Check(alerts.size()==team.mAlerts.size());
        team.mAlerts.clear();
        Value(alerts.size());
        for (auto a:alerts) {
            Value(a.army);Value(Bits(a.position.x));Value(Bits(a.position.y));Value(Bits(a.position.z));
            Value(a.expiry);Value(Bits(a.priority));Value(Bits(a.magnitude));Value(a.air);
        }
    }
    void Sort(TrialData q) {
        std::vector<AiSkirmishStrategicManager::AttackTarget> options;
        for (int j=0;j<q.Count();++j) {
            auto p=q.Spot(j);
            options.push_back({{p.x,p.y,p.z},q.Priority(j),q.Distance(j),q.Threat(j)});
        }
        strategy.RankTargets(options,q.Budget());
        for (auto& option:options) Value(Bits(option.position.x));
        options.clear();
        for (auto& option:strategy.mAttackTargets) Value(Bits(option.position.x));
    }
};
} // namespace attack
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return attack::Cases<attack::Native>(argc,argv);
}

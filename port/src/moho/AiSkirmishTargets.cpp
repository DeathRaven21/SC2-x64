#include "AiStrategyVector.h"
#include "GameSort.h"

namespace Moho {
std::vector<AiSkirmishTeamManager::Alert> AiSkirmishTeamManager::Threats(SimArmy& army) {
    PruneThreats(army);
    return mAlerts;
}

void AiSkirmishStrategicManager::RankTargets(std::vector<AttackTarget>& options,int budget) {
    GameSort(options.begin(),options.end(),budget,[](const AttackTarget& a,const AttackTarget& b) {
        if (a.priority<=0.f && b.priority>0.f) return false;
        if (b.priority<=0.f && a.priority>0.f) return true;
        float left=a.priority*10.f-(a.threat+a.distance);
        float right=b.priority*10.f-(b.threat+b.distance);
        return left>right;
    });
    strategy_vector::Assign(mAttackTargets,options);
}
} // namespace Moho

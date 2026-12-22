#include "AiSkirmishStrategicManager.h"
#include "AiTeamVector.h"
#include "AiSkirmishBaseState.h"
#include "CAiBrain.h"
#include "GameSort.h"
#include "InfluenceMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include <algorithm>

namespace Moho {
void AiSkirmishTeamManager::ReportThreat(SimArmy& army,const gpg::Vector3& pos,
                                         float priority,float magnitude,unsigned air) {
    unsigned tick=unsigned(army.GetSim()->mTick);
    AppendTeamEntry(mAlerts,{army.mConstant.mIndex,pos,tick+150u,priority,magnitude,air});
    PruneThreats(army);
}

void AiSkirmishTeamManager::PruneThreats(SimArmy& army) {
    unsigned tick=unsigned(army.GetSim()->mTick);
    mAlerts.erase(std::remove_if(mAlerts.begin(),mAlerts.end(),
                    [tick](const Alert& a) { return a.expiry<=tick; }),mAlerts.end());
}

void AiSkirmishStrategicManager::SortThreats(std::vector<ThreatSample>& threats,
                                             const gpg::Vector3& center,int budget) {
    auto distance=[&center](const ThreatSample& sample) {
        float z=sample.mPosition.z-center.z,x=sample.mPosition.x-center.x;
        return z*z+x*x;
    };
    GameSort(threats.begin(),threats.end(),budget,
             [&](const auto& a,const auto& b) { return distance(a)<distance(b); });
}

void AiSkirmishStrategicManager::SurveyThreats() {
    auto& army=*mBrain->mArmy;
    const int id=int(army.mConstant.mIndex);
    for (const auto& [name,base]:mBases) {
        if (!base->mState->mActive) continue;
        auto& map=*army.GetInfluenceMap();
        const auto& pos=base->mPosition;
        auto economy=std::int16_t(-map.ThreatAt(pos,2,true,THREATTYPE_Economy,id));
        if (economy<=0) continue;
        auto surface=std::int16_t(-map.ThreatAt(pos,3,true,THREATTYPE_AntiSurface,ALLIANCE_Ally));
        auto air=std::int16_t(-map.ThreatAt(pos,3,true,THREATTYPE_AntiAir,ALLIANCE_Ally));

        // Each query appends to the same list and sorts the entire result.
        // The last distance sort preserves the original tie order.
        std::vector<ThreatSample> threats;
        for (auto type:{THREATTYPE_Air,THREATTYPE_Land,THREATTYPE_Naval})
            map.EnemyThreatsAround(threats,pos,4,type);
        if (threats.empty() || threats.front().mThreat<=0) continue;
        auto enemyAir=map.ThreatAt(pos,4,true,THREATTYPE_Air,ALLIANCE_Enemy);
        auto enemyLand=map.ThreatAt(pos,4,true,THREATTYPE_Land,ALLIANCE_Enemy);
        auto enemyNaval=map.ThreatAt(pos,4,true,THREATTYPE_Naval,ALLIANCE_Enemy);
        SortThreats(threats,pos,int(threats.size()));
        auto selected=std::find_if(threats.begin(),threats.end(),
                                   [](const ThreatSample& s) { return s.mThreat>0; });
        if (selected==threats.end()) continue;
        float ratio=1.f,magnitude=0.f;
        bool airborne=selected->mType==THREATTYPE_Air;
        if (airborne && air>0) {
            magnitude=float(enemyAir);
            ratio=magnitude/float(air);
        } else if ((selected->mType==THREATTYPE_Land || selected->mType==THREATTYPE_Naval) && surface>0) {
            magnitude=float(enemyLand+enemyNaval);
            ratio=magnitude/float(surface);
        }
        float priority=(ratio+(name=="INITIAL" ? 10.f : 5.f))*float(economy);
        if (ratio>=1.35f)
            mTeam->ReportThreat(army,selected->mPosition,priority,magnitude,airborne);
    }
}
} // namespace Moho

#include "AiSkirmishStrategicTask.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "Sim.h"
#include "SimArmy.h"

namespace Moho {
unsigned AiSkirmishStrategicManager::LastSeen(const gpg::Vector3& pos,unsigned mask) const {
    for (const auto& point:mScoutPoints) {
        if (draw::CompareVectorBytes(point.mPosition,pos)) continue;
        if (mask==RECON_Radar) return point.mRadar;
        if (mask==RECON_Sonar) return point.mSonar;
        if (mask==RECON_LOSNow) return point.mLOS;
    }
    return 0;
}

int AiSkirmishStrategicTask::Execute() {
    auto& brain=*mStrategy.mBrain;
    auto& army=*brain.mArmy;
    if (unsigned(brain.mSim->mTick)%10u!=army.mConstant.mIndex) return 1;
    for (auto& point:mStrategy.mScoutPoints) point.Update(brain);
    auto& team=*mStrategy.mTeam;
    if (team.mLeader==army.mConstant.mIndex) {
        mTargetTicks=int(unsigned(mTargetTicks)+1);
        mLeaderTicks=int(unsigned(mLeaderTicks)+1);
        if (mTargetTicks>=30) {
            mTargetTicks=0;
            team.SelectTarget(army);
        }
        if (mLeaderTicks>=300) {
            mLeaderTicks=0;
            team.SelectLeader(army);
        }
    }
    // 0x9608c7 deliberately leaves this counter running after the survey.
    mThreatTicks=int(unsigned(mThreatTicks)+1);
    if (mThreatTicks>5) mStrategy.SurveyThreats();
    UpdateBases();
    mStrategy.mResources->Prune();
    return 1;
}

void AiSkirmishStrategicTask::UpdateBases() {
    if (mStrategy.mBases.empty()) return;
    auto& brain=*mStrategy.mBrain;
    bool full=true;
    for (const auto& [name,base]:mStrategy.mBases) {
        base->CheckFactories();
        base->RefreshMassPoints();
        auto& s=*base->mState;
        if (s.mActive && name!="INITIAL") {
            auto factories=brain.mSim->mRules->ParseCategory("FACTORY");
            int count=base->CountFactories(factories);
            auto threat=brain.mArmy->GetInfluenceMap()->ThreatAt(base->mPosition,1,false,THREATTYPE_Overall,-1);
            if (int(s.mMassBuilt)<1 && count<1 && threat>=10) {
                s.mActive=false;
                mStrategy.mClearExpansionPosition={};
                mStrategy.mEvents->BaseDestroyed();
            }
            auto& target=mStrategy.mClearExpansionPosition;
            if (!draw::CompareVectorBytes(target,base->mPosition) && threat<=0) target={};
        }
        if (full && s.mActive && !base->MeetsMassTarget()) full=false;
    }
    if (full) mStrategy.mEvents->BaseMassExtractorsFull();
}
} // namespace Moho

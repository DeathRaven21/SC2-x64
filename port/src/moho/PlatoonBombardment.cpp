#include "PlatoonBombardment.h"
#include "AiReconDB.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "InfluenceMap.h"
#include "PlatoonOrders.h"
#include "PlatoonTeleport.h"
#include "ReconBlip.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <stdexcept>
#include <vector>

namespace Moho {
namespace {
float DistanceSquared(const gpg::Vector3& a,const gpg::Vector3& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}
} // namespace

Unit* FindBombardmentTarget(const AiSkirmishStrategicManager& strategy,const gpg::Vector3& point,
                            float radius,const gpg::Vector3& origin,float range) {
    auto& army=*strategy.mBrain->mArmy;
    auto* recon=army.GetRecon();
    if (!recon) return nullptr;
    Unit* best=nullptr;
    float score=-1.f;
    for (auto* blip:recon->Blips()) {
        auto* unit=blip?blip->mSource.Get():nullptr;
        if (!unit || unit->IsDead() || !unit->mArmy ||
            !army.IsEnemy(unit->mArmy->mConstant.mIndex) || unit->mUnknown9AF) continue;
        auto& pos=unit->GetPosition();
        if (DistanceSquared(point,pos)>radius*radius || DistanceSquared(origin,pos)>range*range) continue;
        float threat=float(unit->GetUnitBlueprint()->mDefense.mEconomyThreatLevel);
        if (threat>score || score<0.f) {
            best=unit;
            score=threat;
        }
    }
    return best;
}

// 0x8d3bb0, 0x8d4090
PlatoonBombardmentTask::PlatoonBombardmentTask(PlatoonTask& parent,bool tactical)
    : PlatoonTask(&parent),mRange(mPlatoon->MaxRange()),mTactical(tactical) {}

// 0x964f70 artillery, 0x9652f0 tactical missiles. No current enemy or an empty
// threat list leaves the previous position intact.
void PlatoonBombardmentTask::Select(const AiSkirmishStrategicManager& strategy) {
    auto& brain=*strategy.mBrain;
    if (!brain.mCurrentEnemy) return;
    auto& influence=*brain.mArmy->GetInfluenceMap();
    const float cell=float(influence.mCellSize);
    int ring=int(mRange/cell);
    auto origin=PlatoonPosition(*mPlatoon);
    auto aim=[&](const gpg::Vector3& point) {
        if (auto* target=FindBombardmentTarget(strategy,point,cell,origin,mRange)) {
            mPosition=target->GetPosition();
            return true;
        }
        return false;
    };
    const auto& expansion=strategy.mClearExpansionPosition;
    if ((mTactical || mRange<200.f) && draw::CompareVectorBytes(expansion,{}) &&
        DistanceSquared(origin,expansion)<mRange*mRange && aim(expansion)) return;

    std::vector<ThreatSample> cells;
    influence.ThreatsAround(cells,origin,ring,true,THREATTYPE_Economy,
                            int(brain.mCurrentEnemy->mConstant.mIndex));
    if (cells.empty()) return;
    gpg::Vector3 point{};
    int best=-1;
    float distance=-1.f;
    for (auto& candidate:cells) {
        if (candidate.mThreat<=0) continue;
        if (mTactical) {
            // The threshold tracks the maximum while the position follows
            // the last qualifying cell in row-major order.
            if (best>0 && best>2*candidate.mThreat) continue;
            if (candidate.mThreat>best) best=candidate.mThreat;
        } else {
            int score=influence.ThreatAt(candidate.mPosition,1,true,THREATTYPE_Economy,ALLIANCE_Enemy);
            if (best>0 && best>score) continue;
            float next=DistanceSquared(mPosition,candidate.mPosition);
            if (distance>0.f && next>distance*5.f) continue;
            distance=next;
            best=score;
        }
        point=candidate.mPosition;
    }
    if (!draw::CompareVectorBytes(point,{}) || !aim(point)) mPosition=cells.front().mPosition;
}

// 0x8d3ed0, 0x8d43b0
int PlatoonBombardmentTask::Execute() {
    auto& p=*mPlatoon;
    auto* strategy=p.mArmy->GetBrain()->GetStrategicManager();
    if (!strategy) throw std::logic_error("Bombardment needs a strategic manager");
    Select(*strategy);
    if (draw::CompareVectorBytes(mPosition,{})) {
        mPosition.y=p.mSim->mMap->SurfaceHeight(mPosition.x,mPosition.z);
        StopPlatoon(p,AllAssignedSquads);
        AttackPlatoon(p,mPosition);
    }
    return 50;
}
} // namespace Moho

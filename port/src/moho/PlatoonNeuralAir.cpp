#include "PlatoonNeuralAir.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "CommandLine.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "PlatoonCarrierBuild.h"
#include "PlatoonNeuralInputs.h"
#include "PlatoonNeuralSettings.h"
#include "PlatoonTeleport.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <cmath>

namespace Moho {
namespace {
float HorizontalDistanceSquared(const gpg::Vector3& a,const gpg::Vector3& b) {
    float dx=a.x-b.x,dz=a.z-b.z;
    return dz*dz+dx*dx;
}
} // namespace

PlatoonNeuralAirTask::PlatoonNeuralAirTask(PlatoonTask& parent,const CommandLine* args)
    : PlatoonTask(&parent),mOrders(*mPlatoon),mArguments(args) {}             // 0x8e3ff0

PlatoonNeuralAirTask::~PlatoonNeuralAirTask() {
    if (mArguments && mPlatoon->mFlag131 && !mChecked && !mData.mInputs.empty() &&
        !mPlatoon->mArmy->mVariable.mUnknown160 && mDecision.mAction>=0)
        (void)mArguments->Find("/neuralnettraining");
}

void PlatoonNeuralAirTask::Reset() {
    mPlatoon->mText134.clear();
    mPhase=0;
    mMoving=mChecked=mDecision.mAttacked=false;
    mElapsed=0;
}

int PlatoonNeuralAirTask::CheckTeleport(const UnitSet& members) {
    UnitSet left;
    int delay=0;
    float range=-1.f,cost=0;
    for (auto* entity:members.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (!unit || unit->IsDead()) continue;
        if (unit->HasState(UNITSTATE_Teleporting)) return 10;
        auto& a=unit->GetAttributes();
        if (a.mCommandCaps&RULEUCC_Teleport) {
            auto* bp=unit->GetUnitBlueprint();
            unsigned elapsed=unsigned(mSim->mTick)-unsigned(unit->mUnitVariable.mUnknown04[4]);
            // This comparison uses raw ticks, unlike TeleporterReadyTick.
            if (float(elapsed)>=bp->mGeneral.mTeleportCooldown) {
                range=a.mValues[28];
                if (bp->mTransport.mTeleportTime>delay && bp->mTransport.mTeleportTime<2147483648.f)
                    delay=int(bp->mTransport.mTeleportTime);
                cost+=bp->mGeneral.mMoveEnergyCost;
                continue;
            }
        }
        left.Insert(unit);
    }
    auto& p=*mPlatoon;
    float d=std::sqrt(HorizontalDistanceSquared(mGoal,PlatoonPosition(p)));
    if (cost>0 && mMoving && range>d && d>100.f &&
        left.mMembers.size()<members.mMembers.size()*.75f && p.mSkirmishBase) {
        auto* strategy=p.mArmy->GetBrain()->GetStrategicManager();
        if (strategy && strategy->mResources->Available(ESKIRMISHRES_All,ECON_ENERGY)>=cost) {
            p.mFlag12F=false;
            StopPlatoon(p,AllAssignedSquads);
            if (!left.mMembers.empty()) {
                auto* split=p.mArmy->MakePlatoon("","");
                auto* squad=split->GetSquad(SQUADCLASS_Attack);
                if (!squad) squad=&split->AddSquad(SQUADCLASS_Attack,"");
                p.mArmy->RemoveFromPlatoon(left);
                squad->Add(*split,left);
                split->mController->Select(p.mController->mType);
            }
            SIM_Log(*mSim,"Army %i: NeuralAirAttack: Teleport\n",int(p.mArmy->mConstant.mIndex));
            TeleportPlatoon(p,mGoal,AllAssignedSquads);
            return int(10u*(unsigned(delay)+1));
        }
    }
    p.mFlag12F=true;
    return 0;
}

void PlatoonNeuralAirTask::Merge() {
    mMergeTime=0;
    auto& p=*mPlatoon;
    auto* strategy=p.mArmy->GetBrain()->GetStrategicManager();
    auto task=p.mController->mType;
    CPlatoon* other=nullptr;
    if (strategy) {
        if (strategy->mTeam)
            other=strategy->mTeam->FindMergePlatoon(*p.mArmy,mPosition,50.f,p,task);
    } else other=p.mArmy->FindMergePlatoon(mPosition,50.f,p,task);
    if (other) {
        p.Assign(other->Units(),SQUADCLASS_Attack);
        Reset();
    }
}

void PlatoonNeuralAirTask::CheckCarriers() {
    mCarrierTime=0;
    StartPlatoonCarriers(*this,*mPlatoon->mSim);
}

bool PlatoonNeuralAirTask::AtGoal() const {
    return draw::CompareVectorBytes(mGoal,{}) &&
        HorizontalDistanceSquared(mGoal,PlatoonPosition(*mPlatoon))<625.f;
}

void PlatoonNeuralAirTask::Advance(float seconds) {
    mElapsed+=seconds;
    mMergeTime+=seconds;
    mCarrierTime+=seconds;
}

int PlatoonNeuralAirTask::FindRoute() {
    if (mMoving && !AtGoal()) {
        mPhase=2;
        return kTaskAgain;
    }
    auto& p=*mPlatoon;
    mElapsed=0;
    mRoute.clear();
    if (auto* strategy=p.mArmy->GetBrain()->GetStrategicManager()) {
        strategy->AttackRoute(p,mRoute);
    } else {
        std::vector<ThreatSample> threats;
        p.mArmy->GetInfluenceMap()->EnemyThreatsAround(threats,PlatoonPosition(p),5,THREATTYPE_Overall);
        if (!threats.empty()) mRoute.push_back(threats.front().mPosition);
    }
    if (mRoute.empty()) return 50;
    mGoal=mRoute.back();
    ++mPhase;
    StopPlatoon(p,SQUADCLASS_Attack);
    mMergeTime+=1.f;
    mCarrierTime+=1.f;
    return 10;
}

int PlatoonNeuralAirTask::Move() {
    auto& p=*mPlatoon;
    StopPlatoon(p,SQUADCLASS_Attack);
    mMoving=true;
    for (auto& goal:mRoute) {
        SIM_Log(*mSim,"Army %i: NeuralAirAttack: TaskTick State 1 - MoveToLocation Route, (%4.2f, %4.2f)\n",
                int(p.mArmy->mConstant.mIndex),double(goal.x),double(goal.z));
        MovePlatoon(p,goal,false,false,SQUADCLASS_Attack,true);
    }
    if (!mRoute.empty()) p.mText134="Moving";
    ++mPhase;
    Advance(3.f);
    return 30;
}

float PlatoonNeuralAirTask::PickAction() {
    return mDecision.Air(mOrders,*mPlatoon,mPosition,mData.mHostile,mData.mOutputs,mArguments);
}

int PlatoonNeuralAirTask::Decide() {
    auto& p=*mPlatoon;
    auto& orders=mOrders;
    auto* target=SelectReconTarget(p,SQUADCLASS_Attack,orders.mCategory,PlatoonTargetMetric::Nearest,
                                   ALLIANCE_Enemy,true,mPosition,orders.mRadius);
    if (!target || target->IsDead()) {
        if (mElapsed>25.f || !mMoving || AtGoal()) {
            Reset();
            mCarrierTime+=1.f;
        } else Advance(.1f);
        return 1;
    }

    unsigned trainingCount=mData.Evaluate(p,orders,mPosition);
    float score=PickAction();
    if (mDecision.mAction>=0) mTrainingCount=trainingCount;
    if (NeuralSetting<bool>(*mSim,"AI_AnnounceNeuralAirWeights"))
        gpg::LOG_Printf("*AI DEBUG: Army: %i - Highest = %4.4f -- Tick = %i",
                        int(p.mArmy->mConstant.mIndex),double(score),mSim->mTick);
    ++mPhase;
    mMoving=mChecked=false;
    Advance(.1f);
    return 1;
}

void PlatoonNeuralAirTask::CheckTraining() {
    if (mChecked) return;
    mChecked=true;
    // This path only checks for the flag. It doesn't alter the weights.
    if (mDecision.mAction>=0 && mArguments) (void)mArguments->Find("/neuralnettraining");
}

int PlatoonNeuralAirTask::Track() {
    auto* enemy=SelectReconTarget(*mPlatoon,SQUADCLASS_Attack,mOrders.mCategory,
        PlatoonTargetMetric::Nearest,ALLIANCE_Enemy,true,mOrders.mOrigin,mOrders.mSearchRadius);
    bool lost=!enemy || enemy->IsDead();
    bool alive=false;
    auto members=mPlatoon->Units();
    for (auto* e:members.mMembers) {
        if (!static_cast<Unit*>(e)->IsDead()) {
            alive=true;
            break;
        }
    }
    if (!alive || lost) CheckTraining();
    if (lost && mDecision.mAction<0) {
        mData.mInputs.clear();
        ++mPhase;
        mCarrierTime+=1.f;
        return 1;
    }
    ++mThinkCount;
    bool rethink=mThinkCount*10>=NeuralSetting<int>(*mSim,"AI_NeuralRethinkTimeAir");
    if (rethink) CheckTraining();
    auto* current=mOrders.mTarget.Get();
    bool expired=!current || current->IsDead();
    if (rethink || (expired && lost)) {
        --mPhase;
        mDecision.mAttacked=false;
        mThinkCount=0;
        return kTaskAgain;
    }
    if (expired && (mDecision.mAction>=0 || mDecision.mAttacked)) PickAction();
    Advance(1.f);
    return mDecision.mAction>=0?10:15;
}

int PlatoonNeuralAirTask::Execute() {
    auto members=mPlatoon->Units();
    if (!members.mMembers.empty()) mPosition=PlatoonPosition(*mPlatoon);
    if (int delay=CheckTeleport(members)) return delay;
    if (mMergeTime>=7.5f && mPhase<=2) Merge();
    if (mCarrierTime>=3.f) CheckCarriers();
    if (mResult==EPlatoonResult(2)) {
        mResult={};
        Reset();
        return 10;
    }
    switch (mPhase) {
    case 0: return FindRoute();
    case 1: return Move();
    case 2: return Decide();
    case 3: return Track();
    case 4:
        Reset();
        mMergeTime+=1.f;
        mCarrierTime+=1.f;
        return 10;
    default: return 1;
    }
}
} // namespace Moho

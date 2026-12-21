#include "PlatoonNeuralSurface.h"
#include "AbilityBlueprint.h"
#include "AiMarker.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "CommandControl.h"
#include "CommandLine.h"
#include "CommandPath.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "PlatoonAbility.h"
#include "PlatoonCarrierBuild.h"
#include "PlatoonNeuralSettings.h"
#include "PlatoonSurfaceTravel.h"
#include "PlatoonTeleport.h"
#include "PlatoonTransport.h"
#include "PlatoonUnitAbility.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <cmath>

namespace Moho {
namespace {
float HorizontalSq(const gpg::Vector3& a,const gpg::Vector3& b) {
    float dx=a.x-b.x,dz=a.z-b.z;
    return dx*dx+dz*dz;
}
} // namespace

// 0x8ec410, 0x8f4fc0
PlatoonNeuralSurfaceTask::PlatoonNeuralSurfaceTask(PlatoonTask& parent,bool naval,const CommandLine* args)
    : PlatoonTask(&parent),mOrders(*mPlatoon,naval),mArguments(args) {}

PlatoonNeuralSurfaceTask::~PlatoonNeuralSurfaceTask() {
    if (mArguments && mPlatoon->mFlag131 && !mChecked && !mData.mInputs.empty() &&
        !mPlatoon->mArmy->mVariable.mUnknown160 && mDecision.mAction>=0)
        (void)mArguments->Find("/neuralnettraining");
}

void PlatoonNeuralSurfaceTask::Reset() {
    mPlatoon->mText134.clear();
    mPhase=0;
    mMoving=mChecked=mDecision.mAttacked=mDecision.mLandFlag74=false;
    mElapsed=0;
}

void PlatoonNeuralSurfaceTask::Advance(float seconds) {
    mElapsed+=seconds;
    mMergeTime+=seconds;
    if (!mOrders.mNaval) mAbilityTime+=seconds;
    mCarrierTime+=seconds;
}

bool PlatoonNeuralSurfaceTask::AtGoal() const {
    return draw::CompareVectorBytes(mGoal,{}) && HorizontalSq(mGoal,PlatoonPosition(*mPlatoon))<625.f;
}

Unit* PlatoonNeuralSurfaceTask::Enemy(const gpg::Vector3& point,float radius) {
    return SelectReconTarget(*mPlatoon,SQUADCLASS_Attack,mOrders.mCategory,PlatoonTargetMetric::Nearest,
                             ALLIANCE_Enemy,true,point,radius);
}

int PlatoonNeuralSurfaceTask::Travel(const UnitSet& members,float& distance) {
    auto& p=*mPlatoon;
    bool naval=mOrders.mNaval;
    if (!naval) {
        for (auto* member:members.mMembers) {
            auto* unit=static_cast<Unit*>(member);
            if (unit && !unit->IsDead() && unit->mVariable.mLayer==LAYER_Air) return 10;
        }
    }
    UnitSet left;
    bool jump=true;
    float cost=0,range=-1;
    for (auto* member:members.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead()) continue;
        if ((!naval && unit->HasState(UNITSTATE_Teleporting)) || unit->HasState(UNITSTATE_Jumping))
            return 10;
        auto& attr=unit->GetAttributes();
        bool jumping=(attr.mCommandCaps&RULEUCC_Jump)!=0;
        if (jumping || (!naval && (attr.mCommandCaps&RULEUCC_Teleport))) {
            auto& general=unit->GetUnitBlueprint()->mGeneral;
            auto& ticks=unit->mUnitVariable.mUnknown04;
            unsigned previous=unsigned(std::int64_t(float(ticks[jumping?3:4])));
            float elapsed=float(unsigned(mSim->mTick)-previous);
            if (elapsed>=(jumping?general.mJumpCooldown:general.mTeleportCooldown)) {
                range=attr.mValues[jumping?27:28];
                if (!jumping) jump=false;
                cost+=general.mMoveEnergyCost;
                continue;
            }
        }
        left.Insert(unit);
    }
    auto from=PlatoonPosition(p);
    distance=std::sqrt(HorizontalSq(mGoal,from));
    if (cost>0 && mMoving && range>distance && distance>(naval?70.f:25.f) &&
        left.mMembers.size()<members.mMembers.size()*.75f && p.mSkirmishBase) {
        auto* strategy=p.mArmy->GetBrain()->GetStrategicManager();
        float available=strategy?strategy->mResources->Available(ESKIRMISHRES_All,ECON_ENERGY):0.f;
        float pathDistance=0;
        auto* graphs=mSim->mGraphs;
        auto* graph=naval?"AmphibiousGraph":"LandGraph";
        if (graphs && graphs->HasGraph(graph)) {
            std::vector<gpg::Vector3> path;
            auto here=graphs->NearestNode(graph,from);
            auto goal=graphs->NearestNode(graph,mGoal);
            graphs->FindPath(graph,path,pathDistance,here,goal,nullptr,THREATTYPE_StructureAntiSurface);
        }
        if (available>=cost && pathDistance*.65f>=distance) {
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
            SIM_Log(*mSim,naval?"Army %i: NeuralNavalAttack: Jump\n":
                               "Army %i: NeuralLandAttack: Jump/Teleport\n",int(p.mArmy->mConstant.mIndex));
            if (jump) JumpPlatoon(p,mGoal);
            else TeleportPlatoon(p,mGoal,AllAssignedSquads);
            return 50;
        }
    }
    p.mFlag12F=true;
    return 0;
}

void PlatoonNeuralSurfaceTask::CheckAbilities(float distance) {
    auto& p=*mPlatoon;
    auto* enemy=Enemy(mPosition,mOrders.mRadius);
    if (enemy && !enemy->IsDead()) {
        bool deploy=mDecision.mAction>=0 || mDecision.mAttacked || distance<80.f;
        float cost=0;
        UnitSet toggles;
        auto members=p.Units();
        for (auto* member:members.mMembers) {
            auto* unit=static_cast<Unit*>(member);
            if (!unit || unit->IsDead()) continue;
            auto ready=[&](const char* name) {
                auto* power=FindUnitAbility(*unit,name);
                return power && power->mEnabled && power->CanActivate(mSim->mTick)?power:nullptr;
            };
            for (auto name:{"triarmorhalfspeed","speedoverdrive"})
                if (auto* power=ready(name)) cost+=power->mBlueprint->mResource.mOnActivate.mSourceAmount;
            if (auto* power=ready("deploy");deploy && power) {
                if (HorizontalSq(mPosition,unit->GetPosition())>10000.f || !power->mActivated)
                    toggles.Insert(unit);
            }
        }
        auto* base=p.mSkirmishBase;
        auto* strategy=p.mArmy->GetBrain()->GetStrategicManager();
        if (base && base->mResources && strategy && cost>0) {
            float local=base->mResources->Available(ESKIRMISHRES_All,ECON_ENERGY);
            if (strategy->mResources->Available(ESKIRMISHRES_All,ECON_ENERGY)+local>=cost) {
                PlatoonAbility(p,"triarmorhalfspeed");
                PlatoonAbility(p,"speedoverdrive");
            }
        }
        if (!toggles.mMembers.empty()) IssueUnitAbility(*mSim,toggles,"deploy");
    } else PlatoonToggleAbility(p,"deploy",false);

    if (mAbilityTime>=5.f) {
        mAbilityTime=0;
        auto members=p.Units();
        for (auto* member:members.mMembers) {
            auto* unit=static_cast<Unit*>(member);
            if (unit && !unit->IsDead()) StartPlatoonAbilities(*this,*unit);
        }
    }
}

void PlatoonNeuralSurfaceTask::CheckCarriers() {
    if (mCarrierTime<3.f) return;
    mCarrierTime=0;
    StartPlatoonCarriers(*this,*mSim);
}

void PlatoonNeuralSurfaceTask::Merge() {
    if (mMergeTime<7.5f || mPhase>2) return;
    mMergeTime=0;
    auto& p=*mPlatoon;
    auto* strategy=p.mArmy->GetBrain()->GetStrategicManager();
    auto type=p.mController->mType;
    CPlatoon* other=nullptr;
    if (strategy) {
        if (strategy->mTeam)
            other=strategy->mTeam->FindMergePlatoon(*p.mArmy,mPosition,35.f,p,type);
    } else other=p.mArmy->FindMergePlatoon(mPosition,35.f,p,type);
    if (other) {
        p.Assign(other->Units(),SQUADCLASS_Attack);
        Reset();
    }
}

int PlatoonNeuralSurfaceTask::FindRoute() {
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
    if (!mOrders.mNaval) p.mText134="Has Path";
    mGoal=mRoute.back();
    ++mPhase;
    StopPlatoon(p,SQUADCLASS_Attack);
    mMergeTime+=1.f;
    if (!mOrders.mNaval) mAbilityTime+=1.f;
    mCarrierTime+=1.f;
    return 10;
}

int PlatoonNeuralSurfaceTask::Move() {
    auto& p=*mPlatoon;
    auto from=PlatoonPosition(p);
    auto mode=PlatoonPathMove(p);
    bool connected=mode!=PMT_Invalid && PathConnected(*mSim,mode,TruncatedCell(from),TruncatedCell(mGoal));
    bool canLift=PlatoonCanUseTransports(p);
    bool indirect=HorizontalSq(from,mGoal)>40000.f || !connected;
    if (!mOrders.mNaval) {
        auto* gate=FindPlatoonTeleporter(p,mGoal);
        if (indirect && gate && TryPlatoonGate(*this,mRoute)) {
            p.mText134="Using Teleporter";
            ++mPhase;
            return kTaskAgain;
        }
        if (indirect && canLift && TryPlatoonLift(*this,mRoute)) {
            p.mText134="Using Transport";
            ++mPhase;
            return kTaskAgain;
        }
    } else {
        constexpr auto name="USP_NAVALTRANSPORT";
        if (int(p.mArmy->ResearchId(name))>=0 && p.mArmy->HasResearchedTechnology(name) &&
            indirect && canLift && TryPlatoonLift(*this,mRoute)) {
            ++mPhase;
            return kTaskAgain;
        }
    }
    if (!connected) {
        Reset();
        return 1;
    }
    mMoving=true;
    bool first=true;
    for (auto& point:mRoute) {
        MovePlatoon(p,point,first,false,SQUADCLASS_Attack,true);
        first=false;
    }
    auto members=p.Units();
    for (auto* member:members.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead() || !unit->mNavigationAgent) continue;
        if (auto group=unit->mNavigationAgent->mGroup.lock()) {
            group->mFlag09=true;
            break;
        }
    }
    p.mText134="Moving";
    ++mPhase;
    Advance(3.f);
    return 30;
}

float PlatoonNeuralSurfaceTask::PickAction() {
    return mDecision.Surface(mOrders,*mPlatoon,mPosition,mData.mHostile,mData.mOutputs,mArguments);
}

int PlatoonNeuralSurfaceTask::Decide() {
    bool naval=mOrders.mNaval;
    auto* target=Enemy(mPosition,mOrders.mRadius);
    if (!target || target->IsDead()) {
        if (mElapsed>25.f || !mMoving || AtGoal()) {
            Reset();
            if (naval) mCarrierTime+=1.f;
        } else Advance(.1f);
        return 1;
    }

    auto& p=*mPlatoon;
    unsigned trainingCount=mData.Evaluate(p,mOrders,mPosition);
    auto announce=[&] {
        if (naval) return NeuralSetting<bool>(*mSim,"AI_AnnounceNeuralNavalWeights");
        return NeuralSetting<bool>(*mSim,"AI_AnnounceNeuralWeights") || p.mFlag130;
    };
    if (!naval && announce()) DrawPlatoonCircle(p,mOrders.mOrigin,mOrders.mSearchRadius);
    float score=PickAction();
    if (mDecision.mAction>=0) mTrainingCount=trainingCount;
    if (announce())
        gpg::LOG_Printf("*AI DEBUG: Army: %i - Highest = %4.4f -- Tick = %i",
                        int(p.mArmy->mConstant.mIndex),double(score),mSim->mTick);
    ++mPhase;
    mMoving=mChecked=false;
    Advance(.1f);
    return 1;
}

void PlatoonNeuralSurfaceTask::CheckTraining() {
    if (mChecked) return;
    mChecked=true;
    if (mDecision.mAction>=0 && mArguments) (void)mArguments->Find("/neuralnettraining");
}

int PlatoonNeuralSurfaceTask::Track() {
    auto& p=*mPlatoon;
    auto* enemy=Enemy(mOrders.mOrigin,mOrders.mSearchRadius);
    bool lost=!enemy || enemy->IsDead();
    bool alive=false;
    auto members=p.Units();
    for (auto* member:members.mMembers) {
        if (!static_cast<Unit*>(member)->IsDead()) {
            alive=true;
            break;
        }
    }
    if (!alive || lost) CheckTraining();
    if (lost && mDecision.mAction<0) {
        mDecision.mLandFlag74=false;
        mData.mInputs.clear();
        ++mPhase;
        if (mOrders.mNaval) mCarrierTime+=1.f;
        return 1;
    }
    ++mThinkCount;
    auto* setting=mOrders.mNaval?"AI_NeuralRethinkTimeNaval":"AI_NeuralRethinkTime";
    bool rethink=mThinkCount*10>=NeuralSetting<int>(*mSim,setting);
    if (rethink) CheckTraining();
    auto* target=mOrders.mTarget.Get();
    bool expired=!target || target->IsDead();
    if (rethink || (expired && lost)) {
        --mPhase;
        mDecision.mAttacked=mDecision.mLandFlag74=false;
        mThinkCount=0;
        return kTaskAgain;
    }
    if (expired && (mDecision.mAction>=0 || mDecision.mAttacked)) PickAction();
    if (!mOrders.mNaval) {
        float range=p.MinRange();
        if (range>40.f) range=40.f;
        target=mOrders.mTarget.Get();
        if (mDecision.mAction>=0 && target && !target->IsDead() &&
            HorizontalSq(target->GetPosition(),mPosition)<range*range) {
            if (!mDecision.mLandFlag74) MovePlatoon(p,mPosition,true,false,SQUADCLASS_Attack,false);
            if (!MovePlatoonInRange(p,target->GetPosition(),range).empty()) mDecision.mLandFlag74=true;
        } else mDecision.mLandFlag74=false;
    }
    Advance(1.f);
    return mDecision.mAction>=0?10:50;
}

int PlatoonNeuralSurfaceTask::Execute() {
    if (!mOrders.mNaval) SIM_Log(*mSim,"PlatoonAirGuardBaseTask - Task Tick\n");
    auto members=mPlatoon->Units();
    if (!members.mMembers.empty()) mPosition=PlatoonPosition(*mPlatoon);
    float distance=0;
    if (int delay=Travel(members,distance)) return delay;
    if (mOrders.mNaval) {
        Merge();
        CheckCarriers();
    } else {
        CheckAbilities(distance);
        CheckCarriers();
        Merge();
    }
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
        if (!mOrders.mNaval) mAbilityTime+=1.f;
        mCarrierTime+=1.f;
        return 10;
    default: return 1;
    }
}
} // namespace Moho

#include "PlatoonCommander.h"
#include "AbilityBlueprint.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "CommandControl.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "PlatoonAbility.h"
#include "PlatoonEngineerSupport.h"
#include "Sim.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishItem.h"
#include "AiSkirmishOrders.h"
#include "CAiBrain.h"
#include "PlatoonCapture.h"
#include "PlatoonEngineer.h"
#include "PlatoonOrders.h"
#include "PlatoonTeleport.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
namespace {
float DistanceSquared(const gpg::Vector3& point,const gpg::Vector3& center) {
    float x=point.x-center.x,z=point.z-center.z;
    return z*z+x*x;
}

void ReturnToBase(CPlatoon& platoon,const AiSkirmishBase& base) {
    StopPlatoon(platoon,AllAssignedSquads);
    auto pos=base.mPosition;
    MovePlatoon(platoon,pos,false,false,AllAssignedSquads,true);
}
float AvailableEnergy(AiSkirmishBase& base,AiSkirmishStrategicManager& manager) {
    if (!base.mResources) throw std::logic_error("missing commander base resources");
    float local=base.mResources->Available(ESKIRMISHRES_All,ECON_ENERGY);
    return manager.mResources->Available(ESKIRMISHRES_All,ECON_ENERGY)+local;
}
UnitAbilityInfo* Ready(Unit& unit,const char* name,int tick) {
    auto* a=FindUnitAbility(unit,name);
    return a && a->mEnabled && a->CanActivate(tick)?a:nullptr;
}
} // namespace

PlatoonCommanderTask::PlatoonCommanderTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    Initialize();
}

void PlatoonCommanderTask::Initialize() {
    auto* unit=FirstLiveMember(*mPlatoon);
    mCommander.Set(unit);
    if (!unit || !unit->mArmy) return;
    switch (unit->mArmy->mVariable.mFaction) {
    case 0:
        mHunkerId="UCA_HUNKER";
        mOverchargeId="UCA_OVERCHARGE";
        mEscapePodId="UCA_ESCAPEPOD";
        break;
    case 1:
        mHunkerId="CCA_HUNKER";
        mOverchargeId="CCA_OVERCHARGE";
        mEscapePodId="CCA_ESCAPEPOD";
        break;
    case 2:
        mHunkerId="ICA_HUNKER";
        mOverchargeId="ICA_OVERCHARGE";
        mEscapePodId="ICA_ESCAPEPOD";
        mNanitesId="ICP_ROGUENANITES";
        break;
    }
    auto* squad=mPlatoon->GetSquad(SQUADCLASS_Attack);
    if (squad && mSim && mSim->mRules)
        squad->mTargetPriorities={mSim->mRules->ParseCategory("ALLUNITS -AIR")};
}

void PlatoonCommanderTask::ClearJob(Unit& unit,AiSkirmishItem* item) {
    if (item) {
        item->RemoveInstance();
        unit.mSkirmishItem=nullptr;
    }
    mTarget.Set(nullptr);
}

void PlatoonCommanderTask::TryTravel(Unit& unit,AiSkirmishBase& base,AiSkirmishStrategicManager& manager) {
    const auto& general=unit.GetUnitBlueprint()->mGeneral;
    const auto& attrs=unit.GetAttributes();
    bool jump=true;
    float range=-1;
    if (attrs.mCommandCaps&RULEUCC_Jump) range=attrs.mValues[27];
    else if (attrs.mCommandCaps&RULEUCC_Teleport) {
        jump=false;
        range=attrs.mValues[28];
    }
    auto energy=AvailableEnergy(base,manager);
    auto distance=DistanceSquared(unit.GetPosition(),base.mPosition);
    // The original converts the previous tick through float before taking
    // the unsigned difference. Both branches use the raw jump cooldown.
    auto previous=std::uint32_t(std::int64_t(float(unit.mUnitVariable.mUnknown04[3])));
    float elapsed=float(std::uint32_t(mSim->mTick)-previous);
    if (range*range>distance && energy>general.mMoveEnergyCost && elapsed>=general.mJumpCooldown) {
        StopPlatoon(*mPlatoon,AllAssignedSquads);
        if (jump) JumpPlatoon(*mPlatoon,base.mPosition);
        else TeleportPlatoon(*mPlatoon,base.mPosition,AllAssignedSquads);
        mReturning=false;
    }
}

bool PlatoonCommanderTask::Engage(Unit& unit,Unit& target,AiSkirmishBase& base,
                                 AiSkirmishStrategicManager& manager) {
    mReturning=false;
    StopPlatoon(*mPlatoon,AllAssignedSquads);
    auto point=target.GetPosition();
    auto& influence=*unit.mArmy->GetInfluenceMap();
    auto land=influence.ThreatAt(point,0,true,THREATTYPE_Land,-1);
    auto threat=influence.ThreatAt(point,2,true,THREATTYPE_AntiSurface,ALLIANCE_Enemy);
    if (mOvercharge && land>=5 && threat<50) {
        if (auto* ability=Ready(unit,"overcharge",mSim->mTick)) {
            auto available=AvailableEnergy(base,manager);
            auto cost=ability->mBlueprint->mResource.mOnActivate.mSourceAmount;
            if (available>=cost) {
                gpg::LOG_Printf("*AI DEBUG: Army %i: Commander overcharging",int(unit.ArmyIndex()+1));
                if (unit.GetAttributes().mCommandCaps&RULEUCC_Teleport) {
                    auto distance=DistanceSquared(unit.GetPosition(),point);
                    // 0x8c8e84 compares unsquared teleport range to squared distance.
                    if (available>unit.GetUnitBlueprint()->mGeneral.mMoveEnergyCost+cost &&
                        unit.GetAttributes().mValues[28]>distance && distance>400.f)
                        TeleportPlatoon(*mPlatoon,point,AllAssignedSquads);
                }
                PlatoonAbility(*mPlatoon,"overcharge",SCommandTarget(&target));
            }
        }
    }
    if (threat>=15 && (!mOvercharge || threat>=50)) return false;
    AttackPlatoon(*mPlatoon,target,AllAssignedSquads);
    AggressiveMovePlatoon(*mPlatoon,point);
    mPlatoon->mText134="Attacking Target";
    return true;
}

void PlatoonCommanderTask::ChooseJob(Unit& unit,AiSkirmishBase& base,AiSkirmishStrategicManager& manager) {
    auto* item=manager.UnitCapRatio()<1 ? base.mState->mEngineers->Pick(unit):nullptr;
    if (!item) {
        if (!mReturning && DistanceSquared(unit.GetPosition(),base.mPosition)>2500.f) {
            ReturnToBase(*mPlatoon,base);
            mReturning=true;
        }
        return;
    }
    item->AddInstance();
    mReturning=false;
    auto* bp=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(item->mBlueprint);
    if (!bp) throw std::logic_error("commander received a non-engineer job");
    AnnounceEngineerJob(*bp,unit,*unit.mArmy,*unit.mSim);
    auto type=bp->mPlatoonBehavior;
    if (type==ESKIRMISHPLATOONTASK_EngineerBuild) ReserveEngineerJob(*bp,unit,*unit.mArmy->GetBrain());
    StopPlatoon(*mPlatoon,AllAssignedSquads);
    mTarget.Set(nullptr);
    unit.mSkirmishItem=item;
    mPlatoon->mSkirmishBase=&base;
    mPlatoon->mItem=item;
    ++item->mStarts;
    if (bp->mStartupItem) ++manager.mStartupCount;
    if (type==ESKIRMISHPLATOONTASK_EngineerBuild) new PlatoonEngineerBuildTask(*this);
    else if (type==ESKIRMISHPLATOONTASK_EngineerAssist) new PlatoonEngineerAssistTask(*this);
}

int PlatoonCommanderTask::Execute() {
    auto* unit=mCommander.Get();
    if (!unit || unit->IsDead() || !unit->mArmy || !mPlatoon || !mSim) return kTaskDone;
    auto& status=mPlatoon->mText134;
    status.clear();
    auto& army=*unit->mArmy;
    auto research=[&](bool& owned,const std::string& name) {
        if (!owned && !name.empty() && army.HasResearchedTechnology(name)) owned=true;
    };
    research(mHunker,mHunkerId);
    research(mOvercharge,mOverchargeId);
    research(mEscapePod,mEscapePodId);
    research(mRogueNanites,mNanitesId);
    auto* owner=army.GetBrain();
    if (!owner || !owner->mArmy || !owner->mArmy->GetInfluenceMap())
        throw std::logic_error("missing commander influence map");
    auto& brain=*owner;
    auto& influence=*brain.mArmy->GetInfluenceMap();
    auto threat=influence.ThreatAt(unit->GetPosition(),2,true,THREATTYPE_AntiSurface,ALLIANCE_Enemy);
    float health=unit->mVariable.mUnknown1C[0]/unit->mVariable.mUnknown1C[1];
    auto* item=unit->mSkirmishItem;
    constexpr auto busy="Busy: Teleport/Jump/Hunker";
    if (mEscapePod && health<.15f) {
        if (unit->HasState(UNITSTATE_Hunkered)) PlatoonAbility(*mPlatoon,"acu_hunker");
        if (Ready(*unit,"escapepod",mSim->mTick)) {
            gpg::LOG_Printf("*AI DEBUG: Army %i: Commander using escape pod!",int(unit->ArmyIndex()+1));
            ClearJob(*unit,item);
            PlatoonAbility(*mPlatoon,"escapepod");
            status="Escape Pod";
            return kTaskDone;
        }
    }
    if (mHunker) {
        bool hunkered=unit->HasState(UNITSTATE_Hunkered);
        bool want=!hunkered && health<.30f && threat>=15;
        if ((want || (hunkered && threat<=5)) && Ready(*unit,"acu_hunker",mSim->mTick)) {
            gpg::LOG_Printf(want ? "*AI DEBUG: Army %i: Commander hunkering for dear life"
                                 : "*AI DEBUG: Army %i: Commander un-hunkering",int(unit->ArmyIndex()+1));
            ClearJob(*unit,item);
            PlatoonAbility(*mPlatoon,"acu_hunker");
            status=busy;
            return 10;
        }
    }
    if (unit->HasState(UNITSTATE_Teleporting) || unit->HasState(UNITSTATE_Jumping) ||
        unit->HasState(UNITSTATE_Hunkered)) {
        status=busy;
        return 10;
    }
    auto* base=unit->mSkirmishBase;
    if (base) {
        float d=DistanceSquared(unit->GetPosition(),base->mPosition);
        bool retreat=(d>15625.f && !item) || (d>9025.f && mReturning) ||
                     (d>1225.f && ((health<.70f && !mReturning) || threat>(mOvercharge?60:25)));
        if (retreat) {
            if (!mReturning) {
                ReturnToBase(*mPlatoon,*base);
                ClearJob(*unit,item);
                mReturning=true;
            }
            status="Return to Base";
            return 10;
        }
    }
    if (item) {
        status="Building";
        return 10;
    }
    if (!base) return kTaskDone;
    if (auto* target=mTarget.Get(); target && !target->IsDead() && health>.45f &&
        DistanceSquared(base->mPosition,target->GetPosition())<15625.f &&
        DistanceSquared(unit->GetPosition(),target->GetPosition())<mRadius*mRadius) {
        status="Still Attacking Target";
        return 10;
    }
    mTarget.Set(nullptr);
    if (mPhase) return 1;
    auto* strategy=brain.GetStrategicManager();
    if (!strategy) throw std::logic_error("missing commander strategic manager");
    if (mReturning && health<.70f) {
        TryTravel(*unit,*base,*strategy);
        status="Return to Base";
        return 50;
    }
    if (base->Count("uim0002")<5 && mRogueNanites) {
        auto* a=Ready(*unit,"roguenanites",mSim->mTick);
        if (a && AvailableEnergy(*base,*strategy)>a->mBlueprint->mResource.mOnActivate.mSourceAmount)
            PlatoonAbility(*mPlatoon,"roguenanites");
    }
    auto* target=mPlatoon->FindTarget(SQUADCLASS_Attack,ALLIANCE_Enemy,true,unit->GetPosition(),mRadius);
    mTarget.Set(target);
    if (target && health>.45f && DistanceSquared(base->mPosition,target->GetPosition())<15625.f &&
        DistanceSquared(base->mPosition,unit->GetPosition())<15625.f && Engage(*unit,*target,*base,*strategy))
        return 10;
    ChooseJob(*unit,*base,*strategy);
    return 10;
}

PlatoonCommanderHeadTask::PlatoonCommanderHeadTask(PlatoonTask& parent)
    : PlatoonTask(&parent),mCommander(FirstLiveMember(*mPlatoon)) {}           // 0x8c98a0

int PlatoonCommanderHeadTask::Execute() {
    auto* unit=mCommander.Get();
    if (!unit || unit->IsDead()) return kTaskDone;
    if (unit->mSkirmishItem) return 10;
    if (mPhase!=0 && mPhase!=1) return 1;
    auto* base=unit->mSkirmishBase;
    if (!base) return kTaskDone;
    if (!mPhase) {
        float d=DistanceSquared(unit->GetPosition(),base->mPosition);
        if (d>2500.f) {
            if (!mReturning) {
                ReturnToBase(*mPlatoon,*base);
                mReturning=true;
            }
        } else if (!(d>400.f) || !mReturning) {
            ++mPhase;
            mReturning=false;
        }
        return 10;
    }
    auto* item=base->mState->mEngineers->Pick(*unit);
    if (!item) return 1;
    item->AddInstance();
    auto* bp=dynamic_cast<const RAiSkirmishEngineerBlueprint*>(item->mBlueprint);
    if (!bp) throw std::logic_error("commander head received a non-engineer job");
    AnnounceEngineerJob(*bp,*unit,*unit->mArmy,*unit->mSim);
    // The head always starts a build child even if the blueprint specifies
    // a different plan. The commander's start counters are not incremented.
    ReserveEngineerJob(*bp,*unit,*mPlatoon->mArmy->GetBrain());
    unit->mSkirmishItem=item;
    mPlatoon->mSkirmishBase=base;
    mPlatoon->mItem=item;
    new PlatoonEngineerBuildTask(*this);
    return 10;
}
} // namespace Moho

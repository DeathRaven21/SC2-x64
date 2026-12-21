#include "CommandAttack.h"
#include "AiNavigator.h"
#include "BuildOccupancy.h"
#include "CommandDestination.h"
#include "CommandMeleeAttack.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "BoundsTree.h"
#include "DrawMath.h"
#include "EntityScript.h"
#include "LuaVectorMath.h"
#include "NavigationAgent.h"
#include "NavigationFormation.h"
#include "NavigationGoal.h"
#include "NavigationRouteCost.h"
#include "PlatoonNavigation.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include <cmath>
#include <cstring>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
constexpr long long attacking=1LL<<UNITSTATE_Attacking;
std::shared_ptr<NavigationGroup> Group(const Unit& u) {
    return u.mNavigationAgent ? u.mNavigationAgent->mGroup.lock():nullptr;
}

// The formation brake uses the original exponent-halving approximation.
float FastRoot(float value) {
    int bits;
    std::memcpy(&bits,&value,4);
    bits=(bits>>1)+0x1fc00000;
    std::memcpy(&value,&bits,4);
    return value;
}
bool Beyond(Vec point,Vec origin,float range) {
    if (!draw::CompareVectorBytes(origin,{})) return false;
    auto d=point-origin;
    return draw::Sqrt(d.x*d.x+d.y*d.y+d.z*d.z)>range;
}
} // namespace

bool HasMeleeWeapon(const Unit& unit) {
    auto* a=unit.mAttacker;
    if (!a || !a->UsesMeleeRange()) return false;
    unsigned n=a->WeaponCount();
    for (unsigned i=0;i<n;++i) {
        auto* w=a->WeaponAt(i);
        if (w && w->mEnabled && w->mBlueprint && w->mBlueprint->mIsMelee) return true;
    }
    return false;
}

bool AttackPositionBlocked(const Unit& u,const Vec& p) {
    auto* sim=u.mSim;
    if (!sim || !sim->mMap || !WithinMap(*sim->mMap,p,0,u.mArmy && u.mArmy->Flag194())) return true;
    auto& fp=*u.GetFootprint();
    auto cell=FootprintCell(fp,p);
    int layers=sim->mMap->FootprintLayers(cell,fp);
    if (u.mVariable.mLayer==LAYER_Water) layers&=~LAYER_Sub;
    return !sim->mOccupancy || !sim->mOccupancy->Layers(cell,fp,layers);
}

CUnitAttackTargetTask::CUnitAttackTargetTask() : mTarget(static_cast<Entity*>(nullptr)) {}
CUnitAttackTargetTask::CUnitAttackTargetTask(CCommandTask& parent,const SCommandTarget& target,
                                             bool formation,UnitWeapon* weapon)
    : CCommandTask(parent),mParent(&parent),mWeapon(weapon),mTarget(target),mFormation(formation) {}

CUnitAttackTargetTask::~CUnitAttackTargetTask() {
    if (!mUnit) return;
    mUnit->mUnitVariable.mUnknown20&=~attacking;
    Listener<ECommandEvent>::Unsubscribe();
    if (mWeapon) {
        mWeapon->SetTarget({});
        CallEntityMethod(*mWeapon,"OnDisableWeapon");
    }
    if (auto* a=mUnit->mAttacker) {
        Listener<EAiAttackerEvent>::Unsubscribe();
        a->ClearTarget();
    }
    if (auto* nav=mUnit->mNavigator) {
        nav->SetMoving(true);
        AbortMove();
        auto* cmd=mUnit->mCommandQueue ? mUnit->mCommandQueue->Front():nullptr;
        if (!cmd || cmd->mVariable.mType!=UNITCOMMAND_FormPatrol) nav->SetMoving(false);
    }
}

void CUnitAttackTargetTask::ClearIfUnpacking() {
    if (mUnit->HasState(UNITSTATE_Immobile) && mUnit->GetUnitBlueprint()->mAI.mAttacker.mNeedUnpack &&
        mUnit->mAttacker) mUnit->mAttacker->SetDesiredTarget({});
}

void CUnitAttackTargetTask::Begin() {
    mUnit->mUnitVariable.mUnknown20|=attacking;
    mCommand=mUnit->mCommandQueue ? mUnit->mCommandQueue->Front():nullptr;
    if (mCommand) {
        mCommand->mUnknown14C=true;
        mCommand->Subscribe(*this);
    }
    if (mUnit->mAttacker) Listener<EAiAttackerEvent>::Unsubscribe();
    mMobile=mTarget.mEntity.Get() && mTarget.mMobile;
    RememberTarget();
    ClearIfUnpacking();
    if (mUnit->GetUnitBlueprint()->mAir.mCanFly) mFirst=false;
    if (mWeapon) CallEntityMethod(*mWeapon,"OnEnableWeapon");
}

float CUnitAttackTargetTask::AttackRange() const {
    auto* w=mWeapon;
    if (!w && mUnit->mAttacker) w=mUnit->mAttacker->SelectWeapon(*mUnit,mTarget);
    if (w) return w->mBlueprint->mMaxRadius;
    if (!mCommand || mCommand->mUnits.mMembers.size()==1) return 0;
    for (auto* e:mCommand->mUnits.mMembers) {
        auto* peer=e ? e->AsUnit():nullptr;
        if (!peer || !peer->mAttacker) continue;
        if (auto* other=peer->mAttacker->SelectWeapon(*peer,mTarget))
            return other->mBlueprint->mMaxRadius;
    }
    return 0;
}

void CUnitAttackTargetTask::SetGoal(const Vec& p) {
    if (auto* nav=mUnit->mNavigator) nav->SetGoalXYZ(p,false);
}
void CUnitAttackTargetTask::Track(Entity* target) {
    if (auto* nav=mUnit->mNavigator) nav->Track(target);
}
bool CUnitAttackTargetTask::RememberTarget() {
    if (mTarget.IsValid()) mPosition=mTarget.Position(false);
    if (!HasCoordinates(mPosition)) mPosition=mUnit->GetPosition();
    return true;
}
bool CUnitAttackTargetTask::Within(float range) const {
    auto p=mPosition;
    if (mTarget.IsValid()) p=mTarget.Position(false);
    else if (!HasCoordinates(p)) return false;
    auto d=mUnit->GetPosition()-p;
    return float(draw::Sqrt(d.z*d.z+d.x*d.x))<range;
}

bool CUnitAttackTargetTask::Approach() {
    auto* a=mUnit->mAttacker;
    ClearIfUnpacking();
    if (!RememberTarget()) return false;
    auto group=Group(*mUnit);
    auto* weapon=a ? a->SelectWeapon(*mUnit,mTarget):nullptr;
    if (group) {
        Vec p=mPosition;
        if (mTarget.IsValid() && mTarget.mEntity.Get()) p=mTarget.Position(false);
        else if (!HasCoordinates(p)) return false;
        if (auto* nav=mUnit->mNavigator) {
            nav->SetGoalXYZ(p,false);
            p=nav->CurrentGoal();
            if (EstimateCellDistance(TruncatedCell(p),group->mState.mGoalCell)>group->mUnknown58)
                nav->SetMoving(true);
        }
    } else if (mFirst && weapon) SetGoal(mTarget.Position(false));
    else if (mMobile && mTarget.IsValid() && mTarget.mEntity.Get()) Track(mTarget.mEntity.Get());
    else SetGoal(!mMobile && mTarget.IsValid() ? mTarget.Position(false):mPosition);
    mFirst=false;
    return true;
}

void CUnitAttackTargetTask::FollowTarget() {
    if (mTarget.IsValid() && mTarget.mEntity.Get()) Track(mTarget.mEntity.Get());
}
void CUnitAttackTargetTask::AbortMove() {
    if (auto* nav=mUnit->mNavigator) nav->AbortMove(false);
}
bool CUnitAttackTargetTask::AssignTarget(const SCommandTarget& t) {
    auto* a=mUnit->mAttacker;
    if (!a) return false;
    if (a->DesiredTarget().SameEntity(t)) {
        a->ResetEvent();
        return false;
    }
    a->SetDesiredTarget(t);
    a->Subscribe(*this);
    return true;
}

bool CUnitAttackTargetTask::AllowedToPursue() const {
    auto* target=mTarget.Resolve();
    if (auto* unit=target ? target->AsUnit():nullptr)
        if (unit->HasState(UNITSTATE_InKnockback) || unit->HasFlag(1)) return false;
    const auto& ai=mUnit->GetUnitBlueprint()->mAI;
    auto position=mUnit->GetPosition();
    if (mUnit->HasState(UNITSTATE_GuardBusy)) {
        if (mUnit->mUnknown9AF) {
            if (Beyond(position,mUnit->mGuardState->position,ai.mGuardReturnRadius)) return false;
        } else if (auto* guarded=mUnit->GuardTarget()) {
            auto* agent=guarded->mNavigationAgent;
            if (agent && (agent->mUnknown28<=1 || agent->mUnknown28==4)) return false;
            auto& hp=guarded->mVariable.mUnknown1C;
            if (hp[0]<hp[1]) return false;
        }
    }
    auto* escort=mUnit->EscortTarget();
    return !Beyond(position,escort ? escort->GetPosition():mUnit->mGuardState->escortPosition,
                   ai.mEscortDefendRadius);
}

int CUnitAttackTargetTask::Retreat(IAiAttacker& a) {
    if (!a.TooClose(mTarget)) {
        Approach();
        mUnknown24=Approaching;
        return kTaskAgain;
    }
    auto p=mTarget.Position(false);
    auto away=mUnit->GetPosition()-p;
    draw::SetMagnitude(away,mUnit->GetUnitBlueprint()->mAI.mGuardScanRadius);
    p=p+away;
    AdjustCommandDestination(*mUnit,p,{},mUnit->mArmy && mUnit->mArmy->Flag194(),0);
    if (auto* nav=mUnit->mNavigator) {
        auto cell=mUnit->mNavigationAgent ? SOCellPos::FromCenter({p.x,p.z},0,0)
                                        : FootprintCell(*mUnit->GetFootprint(),p);
        nav->SetGoal(NavigationGoal(cell),false);
        ClearIfUnpacking();
    }
    return 10;
}

int CUnitAttackTargetTask::UpdateApproach(IAiAttacker* a,IAiNavigator* nav,UnitWeapon* w) {
    const bool lost=mTarget.LostOrDead();
    if (!mTarget.IsValid() || lost) {
        if (!nav || (a && a->InRadius(mPosition))) return kTaskDone;
        if (nav->GetStatus()==AINAVSTATUS_Idle) Approach();
        return 1;
    }
    auto* agent=mUnit->mNavigationAgent;
    bool ready=a && a->InRange(w,mTarget);
    const bool outside=!ready;
    if (ready && !mUnit->mUnknown9AF && w && agent) {
        float radius=FastRoot(w->mAttributes.mMaxRadiusSq)-1;
        if (radius>1 && radius<FastRoot(agent->mSteering.mDistanceSquared)) ready=false;
    }
    auto group=Group(*mUnit);
    if (group && ready && !(agent->mMotionFlags&1)) ReleaseFormationMembers(*group);

    const auto& air=mUnit->GetUnitBlueprint()->mAir;
    if ((ready && (mUnit->GetAttributes().mFireState==FIRESTATE_HoldGround ||
                   (w && a->TrajectoryClear(*w,mTarget)))) || Within(air.mEngageDistance)) {
        if (a && !a->CanTarget(*mUnit,mTarget)) return kTaskDone;
        if (nav) nav->SetMoving(true);
        AssignTarget(mTarget);
        // An ordinary order now sleeps until its subscribed attacker reports a result.
        // Explicit weapons are polled, as their script decides when they can fire.
        if (!mWeapon) return kTaskWait;
        mWeapon->SetTarget(mTarget);
        mUnknown24=Firing;
        return 1;
    }
    if (!w && mCommand && mCommand->mUnits.mMembers.size()>1 && Within(AttackRange()+5.f)) {
        if (nav) nav->SetMoving(true);
        mUnknown24=Firing;
        return 1;
    }
    if (a && a->TooClose(mTarget)) {
        mUnknown24=BackAway;
        return 1;
    }
    if (!outside || !nav) return 1;
    if (a && a->DesiredTarget().mType==STITARGET_None &&
        CurrentCommandType(*mUnit)==UNITCOMMAND_FormPatrol && a->BeyondGuardRadius(mTarget)) {
        if (mResultOut) *mResultOut=AIRESULT_Fail;
        mUnknown24=Finish;
        return 1;
    }
    if (group && mFormation) {
        bool placed=(group->mPlacementFlags&1)!=0;
        if (placed!=bool(agent->mMotionFlags&1)) nav->SetMoving(placed);
    }
    if (mTarget.IsValid() && mTarget.mEntity.Get() && !mUnit->mUnknown9AF) {
        auto p=mTarget.Position(false);
        if (!UnitCanPathTo(*mUnit,int(p.x),int(p.z))) return 1;
    }
    if (nav->GetStatus()==AINAVSTATUS_Idle) Approach();
    else if (mMobile) {
        auto p=mTarget.Position(false);
        auto d=mPosition-p;
        float distance=float(draw::Sqrt(d.z*d.z+d.y*d.y+d.x*d.x));
        if (distance>(air.mCanFly ? 2.f:10.f) && !AttackPositionBlocked(*mUnit,p)) {
            FollowTarget();
            RememberTarget();
        }
    }
    return 1;
}

int CUnitAttackTargetTask::UpdateFiring(IAiAttacker* a) {
    auto* bp=mUnit->GetUnitBlueprint();
    if (!bp->mAir.mCanFly) AbortMove();
    if (a && !a->CanTarget(*mUnit,mTarget)) return kTaskDone;
    float angle=bp->mAI.mAttacker.mAttackAngle;
    if (angle>0 && mTarget.IsValid()) {
        auto forward=draw::RotateZ(mUnit->GetTransform().rotation);
        auto dir=draw::Unit(mTarget.Position(false)-mUnit->GetPosition());
        float side=dir.z*forward.x-forward.z*dir.x;
        float radians=angle*(side>0 ? 0.017453292f:-0.017453292f);
        if (auto* motion=mUnit->mUnitMotion)
            motion->SetHeading(draw::AxisAngle({0,1,0},radians).Rotate(dir));
        return 10;
    }
    if (!mWeapon) return 1;
    if (!TestEntityMethod(*mWeapon,"CanWeaponFire")) return 10;
    if (!draw::CompareVectorBytes(mUnit->GetPosition(),mUnit->mVariable.mTransform44.position) &&
        mUnit->HasUnitMotion() && !mWeapon->mHasFiringSolution) {
        Approach();
        mUnknown24=Approaching;
        return 1;
    }
    if (!mWeapon->mEnabled || !mWeapon->CanFireAt(mTarget)) return 1;
    mUnknown24=Finish;
    return 10;
}

int CUnitAttackTargetTask::Execute() {
    auto* a=mUnit->mAttacker;
    auto* nav=mUnit->mNavigator;
    auto* w=mWeapon ? mWeapon:(a ? a->SelectWeapon(*mUnit,mTarget):nullptr);
    auto& bp=*mUnit->GetUnitBlueprint();
    bool surface=bp.mAI.mAttacker.mAutoSurfaceToAttack &&
                 mUnit->mUnitVariable.mMovement==RULEUMT_SurfacingSub && mUnit->mVariable.mLayer==LAYER_Sub;
    bool direct=mUnit->HasCategory("DIRECTFIRE");
    if (!mTarget.IsValid() || (!w && !mFormation && !direct && !surface) || !AllowedToPursue())
        return kTaskDone;
    switch (mUnknown24) {
    case Start:
        Begin();
        mUnknown24=WaitForGroup;
        [[fallthrough]];
    case WaitForGroup:
        if (!mCommand) return kTaskDone;
        if (!mCommand->mLinked.empty() && !mCommand->LinkedFlagsSet()) return 10;
        mUnknown24=Choose;
        return kTaskAgain;
    case Choose:
        if (!mUnit->HasUnitMotion() ||
            (a && a->InRange(w,mTarget) && (!bp.mAir.mHoverOverAttack || a->InHoverRange(mTarget)) &&
             ((w && a->TrajectoryClear(*w,mTarget)) || mUnit->GetAttributes().mFireState==FIRESTATE_HoldGround) &&
             (!bp.mAir.mCanFly || mUnit->mVariable.mLayer==LAYER_Air))) {
            AssignTarget(mTarget);
            if (nav) nav->SetMoving(true);
            mUnknown24=Firing;
            return kTaskAgain;
        }
        if (surface && !w && mTarget.IsValid() && !mTarget.LostOrDead()) {
            if (!mUnit->mUnitVariable.mFlags68[1]) return kTaskDone;
            NavigationGoal goal(FootprintCell(*mUnit->GetFootprint(),mUnit->GetPosition()));
            goal.layer=LAYER_Water;
            ChangeLayerCommand(*this,goal);
        }
        Approach();
        mUnknown24=Approaching;
        return kTaskAgain;
    case BackAway: return a ? Retreat(*a):kTaskDone;
    case Approaching: return UpdateApproach(a,nav,w);
    case Firing: return UpdateFiring(a);
    case Finish: AbortMove(); break;
    }
    return kTaskDone;
}

void CUnitAttackTargetTask::Wake() {
    if (!mThread) return;
    mThread->mPending=0;
    if (mThread->mWaiting) mThread->StopWaiting();
}

void CUnitAttackTargetTask::OnEvent(EAiAttackerEvent event) {
    if (mUnknown24==Finish) return;
    auto finish=[&](EAiResult result) {
        if (mResultOut) *mResultOut=result;
        mUnknown24=Finish;
    };
    if (!mTarget.IsValid()) mUnknown24=mUnit->HasUnitMotion() ? Approaching:Finish;
    else switch (int(event)) {
    case AIATTACKEVENT_AcquiredDesiredTarget: mUnknown24=Firing; break;
    case AIATTACKEVENT_OutOfRange:
        if (mUnit->HasUnitMotion()) mUnknown24=Choose;
        else finish(AIRESULT_Fail);
        break;
    case 3:
        if (mUnit->HasUnitMotion()) finish(AIRESULT_Fail);
        else mUnknown24=Firing;
        break;
    case AIATTACKEVENT_Success:
    case 8: finish(AIRESULT_Success); break;
    case 5: finish(AIRESULT_Fail); break;
    case 6: mUnknown24=Choose; break;
    case 7:
        if (mUnit->HasUnitMotion()) mUnknown24=BackAway;
        else finish(AIRESULT_Fail);
        break;
    }
    Wake();
}

void CUnitAttackTargetTask::OnEvent(ECommandEvent) {
    if (!mCommand) return;
    if (!mCommand->mTarget.mEntity.Get() && mTarget.mEntity.Get()) mUnknown24=Finish;
    else {
        mTarget=mCommand->mTarget;
        if (auto* a=mUnit->mAttacker) {
            if (!mTarget.mEntity.Get()) {
                a->OnHaltFire();
                AssignTarget({});
            } else if (a->DesiredTarget().IsValid()) AssignTarget(mTarget);
        }
        mUnknown24=Choose;
    }
    Wake();
}

CCommandTask* CommandTaskFactory::Attack(CCommandTask& parent,const SCommandTarget& t,UnitWeapon* weapon) {
    if (HasMeleeWeapon(*parent.mUnit)) return new CUnitMeleeAttackTargetTask(parent,t,false);
    return new CUnitAttackTargetTask(parent,t,false,weapon);
}
CCommandTask* CommandTaskFactory::FormAttack(CCommandTask& parent,const SCommandTarget& t) {
    if (HasMeleeWeapon(*parent.mUnit)) return new CUnitMeleeAttackTargetTask(parent,t,true);
    return new CUnitAttackTargetTask(parent,t,true,nullptr);
}
} // namespace Moho

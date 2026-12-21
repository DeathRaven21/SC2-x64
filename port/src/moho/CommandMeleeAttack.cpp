#include "CommandMeleeAttack.h"
#include "AiNavigator.h"
#include "AiReconDB.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CommandAttack.h"
#include "CommandBoarding.h"
#include "CommandDestination.h"
#include "CommandQueue.h"
#include "DrawMath.h"
#include "EntitySet.h"
#include "EntitySpatial.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "gpg/RectOps.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
constexpr long long attacking=1LL<<UNITSTATE_Attacking;
bool LargeMovingUnit(const Unit& u) {
    if (!u.HasUnitMotion()) return false;
    auto& fp=*u.GetFootprint();
    return std::max(fp.mSizeX,fp.mSizeZ)>1;
}
Vec PredictedPosition(const Unit& u) {
    if (u.mNavigator && draw::CompareVectorBytes(u.GetPosition(),u.mVariable.mTransform44.position))
        return u.mNavigator->CurrentGoal();
    return u.GetPosition();
}
bool FindContactCell(Unit& self,Unit& opponent,SOCellPos& result) {
    return LargeMovingUnit(opponent) ? FindHullBoardingCell(self,opponent,result)
                                     : FindBoardingCell(self,opponent,result);
}
bool Intersects(const Entity& entity,const draw::Box3f& box) {
    auto* shape=entity.mSpatial ? entity.mSpatial->collision.get():nullptr;
    float depth;
    return shape && shape->IntersectBox(box,depth);
}
} // namespace

bool InSameFootprintCell(const Unit& unit,const Vec& p) {
    auto& fp=*unit.GetFootprint();
    auto from=FootprintCell(fp,unit.GetPosition()),to=FootprintCell(fp,p);
    return from.x==to.x && from.z==to.z;
}

CUnitMeleeAttackTargetTask::CUnitMeleeAttackTargetTask()
    : mTarget(static_cast<Entity*>(nullptr)) {}
CUnitMeleeAttackTargetTask::CUnitMeleeAttackTargetTask(CCommandTask& parent,
        const SCommandTarget& target,bool formation)
    : CCommandTask(parent),mParent(&parent),mTarget(target),mFormation(formation) {}

CUnitMeleeAttackTargetTask::~CUnitMeleeAttackTargetTask() {
    if (!mUnit) return;
    Release();
    mUnit->mUnitVariable.mUnknown20&=~attacking;
    mUnit->SetBuildTarget(nullptr);
    Listener<ECommandEvent>::Unsubscribe();
    if (auto* nav=mUnit->mNavigator) nav->SetMoving(false);
    if (auto* a=mUnit->mAttacker) {
        Listener<EAiAttackerEvent>::Unsubscribe();
        a->ClearTarget();
    }
    AbortMove();
}

void CUnitMeleeAttackTargetTask::ResumeGoal() {
    if (auto* nav=mUnit->mNavigator) nav->SetGoal(NavigationGoal(mCell),false);
}
void CUnitMeleeAttackTargetTask::SetGoal(SOCellPos cell) {
    if (auto* nav=mUnit->mNavigator) {
        nav->SetGoal(NavigationGoal(cell),false);
        mCell=cell;
    }
}
void CUnitMeleeAttackTargetTask::MoveTo(Vec p) {
    SetGoal(mUnit->mNavigationAgent ? SOCellPos::FromCenter({p.x,p.z},0,0)
                                    : FootprintCell(*mUnit->GetFootprint(),p));
}
void CUnitMeleeAttackTargetTask::Track(Entity& e) {
    if (auto* nav=mUnit->mNavigator) {
        nav->Track(&e);
        mCell=FootprintCell(*e.GetFootprint(),e.mVariable.mTransform28.position);
    }
}
void CUnitMeleeAttackTargetTask::RememberTarget() {
    if (mTarget.IsValid()) mPosition=mTarget.Position(false);
    if (!HasCoordinates(mPosition)) mPosition=mUnit->GetPosition();
}
bool CUnitMeleeAttackTargetTask::WithinScanRadius() const {
    auto d=mUnit->GetPosition()-(mTarget.IsValid()?mTarget.Position(false):mPosition);
    return float(draw::Sqrt(d.z*d.z+d.x*d.x))<mUnit->GetUnitBlueprint()->mAI.mGuardScanRadius;
}
void CUnitMeleeAttackTargetTask::ClearIfUnpacking() {
    if (mUnit->HasState(UNITSTATE_Immobile) && mUnit->GetUnitBlueprint()->mAI.mAttacker.mNeedUnpack &&
        mUnit->mAttacker) mUnit->mAttacker->SetDesiredTarget({});
}
void CUnitMeleeAttackTargetTask::Approach() {
    ClearIfUnpacking();
    RememberTarget();
    if (!mFirst && mTarget.IsValid() && mReserved) ResumeGoal();
    else MoveTo(mPosition);
    mFirst=false;
}
void CUnitMeleeAttackTargetTask::FollowTarget() {
    if (mTarget.IsValid())
        if (auto* e=mTarget.mEntity.Get()) Track(*e);
}
void CUnitMeleeAttackTargetTask::Release() {
    if (mReserved) {
        ReleaseCommandArea(*mUnit);
        mReserved=false;
    }
}
void CUnitMeleeAttackTargetTask::AbortMove() {
    Release();
    if (auto* nav=mUnit->mNavigator) nav->AbortMove(true);
}
bool CUnitMeleeAttackTargetTask::AssignTarget(const SCommandTarget& target) {
    auto* a=mUnit->mAttacker;
    if (!a) return false;
    if (a->DesiredTarget().SameEntity(target)) {
        a->ResetEvent();
        return false;
    }
    a->SetDesiredTarget(target);
    return true;
}
Vec CUnitMeleeAttackTargetTask::CellCenter() const {
    auto& fp=*mUnit->GetFootprint();
    return {float(mCell.x)+.5f*fp.mSizeX,0,float(mCell.z)+.5f*fp.mSizeZ};
}

bool CUnitMeleeAttackTargetTask::TouchesTarget() const {
    if (!mTarget.IsValid()) return false;
    auto* e=mTarget.Resolve();
    auto* other=e ? e->AsUnit():nullptr;
    if (!other) return false;
    auto cell=CellCenter();
    if (LargeMovingUnit(*other)) {
        auto& fp=*mUnit->GetFootprint();
        draw::Box3f inner{cell,{{1,0,0},{0,1,0},{0,0,1}},{fp.mSizeX*.5f,1000,fp.mSizeZ*.5f}};
        auto outer=inner;
        outer.extent.x+=1;
        outer.extent.z+=1;
        return Intersects(*other,outer) && !Intersects(*other,inner);
    }
    auto p=PredictedPosition(*other);
    return gpg::Touches(mUnit->GetUnitBlueprint()->FootprintBounds({cell.x,cell.z}),
                        other->GetUnitBlueprint()->FootprintBounds({p.x,p.z}));
}

Unit* CUnitMeleeAttackTargetTask::PickTarget(bool& foundCell) {
    foundCell=false;
    auto* army=mUnit->mArmy;
    auto* world=mUnit->mSim ? mUnit->mSim->mOccupancy:nullptr;
    if (!army || !world || !army->GetRecon()) return nullptr;
    auto* a=mUnit->mAttacker;
    gpg::fastvector_n<SpatialHit,20> hits;
    world->QueryRadius(mUnit->GetPosition(),mUnit->GetUnitBlueprint()->mAI.mGuardScanRadius,0x100,hits);
    EntitySet candidates;
    for (const auto& hit:hits) {
        auto* e=hit.entity;
        if (!e || e->mVariable.mUnknown115 || e->mUnknown1A1) continue;
        auto* u=e->AsUnit();
        if (!u || !army->IsEnemy(e->ArmyIndex()) || e->HasCategory("BENIGN")) continue;
        // The filter in 0x6e84ae checks the order target, even for another candidate.
        if (army->GetRecon()->FindBlip(u) && (!a || a->CanTarget(*mUnit,mTarget)))
            candidates.Insert(e);
    }
    Unit* best=nullptr;
    Unit* fallback=nullptr;
    float bestScore=std::numeric_limits<float>::infinity(),nearest=bestScore;
    for (auto* e:candidates.mMembers) {
        auto* u=e->AsUnit();
        auto delta=mUnit->GetPosition()-u->GetPosition();
        float score=delta.z*delta.z+delta.x*delta.x;
        if (mTarget.IsValid() && mTarget.Resolve()==e) score=0;
        else {
            auto* focus=u->mBuildTarget.Get();
            score*=u->HasState(UNITSTATE_Attacking) && focus && focus->AsUnit()==mUnit ? .25f:4.f;
        }
        if (score<bestScore) {
            SOCellPos cell;
            if (HasMeleeWeapon(*u) && u->HasState(UNITSTATE_Attacking) && !u->mBuildTarget.Get()) {
                auto midpoint=(mUnit->GetPosition()+u->GetPosition())*.5f;
                cell=FootprintCell(*mUnit->GetFootprint(),midpoint);
            } else cell=FootprintCell(*u->GetFootprint(),PredictedPosition(*u));
            if (FindContactCell(*mUnit,*u,cell)) {
                best=u;
                mCell=cell;
                bestScore=score;
            }
        }
        if (score<nearest) {
            fallback=u;
            nearest=score;
        }
    }
    foundCell=best!=nullptr;
    return best ? best:fallback;
}

void CUnitMeleeAttackTargetTask::Begin() {
    mUnit->mUnitVariable.mUnknown20|=attacking;
    if (!mFormation && mUnit->mNavigator) mUnit->mNavigator->SetMoving(true);
    mCommand=mUnit->mCommandQueue ? mUnit->mCommandQueue->Front():nullptr;
    if (mCommand) {
        mCommand->mUnknown14C=true;
        mCommand->Subscribe(*this);
    }
    if (mUnit->mAttacker) Listener<EAiAttackerEvent>::Unsubscribe();
    mMobile=mTarget.mEntity.Get() && mTarget.mMobile;
    RememberTarget();
    ClearIfUnpacking();
}

void CUnitMeleeAttackTargetTask::Reserve(Vec point) {
    ReserveCommandArea(*mUnit,mUnit->GetFootprint()->Bounds(SCoordsVec2{point.x,point.z}),false);
    mReserved=true;
}
void CUnitMeleeAttackTargetTask::ReserveCell() {
    Reserve(mUnit->GetFootprint()->Center(*mUnit->mSim->mMap,mCell));
}
int CUnitMeleeAttackTargetTask::SelectOpponent() {
    Release();
    bool foundCell;
    auto* other=PickTarget(foundCell);
    if (!other) {
        mUnknown24=Withdraw;
        return 1;
    }
    mTarget=SCommandTarget(other);
    if (foundCell) ReserveCell();
    Approach();
    mUnit->SetBuildTarget(foundCell ? other:nullptr);
    if (!foundCell) {
        mUnknown24=Approaching;
        return 5;
    }
    mUnknown24=Closing;
    if (other->HasState(UNITSTATE_Attacking) && !other->mBuildTarget.Get() && other->mAttacker)
        other->mAttacker->AssignFocus(mUnit);
    return 1;
}

int CUnitMeleeAttackTargetTask::Execute() {
    auto* nav=mUnit->mNavigator;
    auto* a=mUnit->mAttacker;
    if (!mTarget.IsValid() && mUnit->mCommandQueue && mUnit->mCommandQueue->Second()) return kTaskDone;
    auto* escort=mUnit->EscortTarget();
    auto center=escort ? escort->GetPosition():mUnit->mGuardState->escortPosition;
    if (draw::CompareVectorBytes(center,{})) {
        auto d=mUnit->GetPosition()-center;
        if (draw::Sqrt(d.y*d.y+d.z*d.z+d.x*d.x)>mUnit->GetUnitBlueprint()->mAI.mEscortDefendRadius)
            return kTaskDone;
    }
    switch (mUnknown24) {
    case Start:
        Begin();
        mUnknown24=WaitForGroup;
        [[fallthrough]];
    case WaitForGroup:
        if (!mCommand) return kTaskDone;
        if (!mCommand->mLinked.empty() && !mCommand->LinkedFlagsSet()) return 10;
        mUnknown24=Follow;
        return kTaskAgain;
    case FindTarget: return SelectOpponent();
    case Follow:
        if (a) a->Subscribe(*this);
        Approach();
        mUnknown24=Approaching;
        return 1;
    case Approaching:
        if (WithinScanRadius()) {
            mFormation=false;
            if (nav) nav->SetMoving(true);
            mUnknown24=FindTarget;
        } else if (nav && nav->GetStatus()==AINAVSTATUS_Idle) mUnknown24=Follow;
        else if (mMobile && mTarget.IsValid()) {
            auto d=mPosition-mTarget.Position(false);
            if (draw::Sqrt(d.z*d.z+d.y*d.y+d.x*d.x)>10) {
                FollowTarget();
                RememberTarget();
            }
        }
        return 1;
    case Closing:
        if (!TouchesTarget()) {
            AssignTarget(SCommandTarget(static_cast<Entity*>(nullptr)));
            mUnknown24=FindTarget;
        } else if (InSameFootprintCell(*mUnit,CellCenter())) {
            AssignTarget(mTarget);
            mUnknown24=Fighting;
        }
        return 1;
    case Fighting:
        AbortMove();
        return kTaskWait;
    case Withdraw: {
        auto p=mUnit->GetPosition();
        AdjustCommandDestination(*mUnit,p,{},mUnit->mArmy && mUnit->mArmy->Flag194(),1);
        Reserve(p);
        MoveTo(p);
        mUnknown24=Finish;
        return 20;
    }
    case Finish: AbortMove();break;
    }
    return kTaskDone;
}

void CUnitMeleeAttackTargetTask::ResumeThread() {
    if (mThread) {
        mThread->mPending=0;
        if (mThread->mWaiting) mThread->StopWaiting();
    }
}
void CUnitMeleeAttackTargetTask::MatchFocus() {
    auto* e=mUnit->mBuildTarget.Get();
    auto* other=e ? e->AsUnit():nullptr;
    if (!other || !other->mNavigator) return;
    auto cell=FootprintCell(*other->GetFootprint(),other->mNavigator->CurrentGoal());
    if (!FindContactCell(*mUnit,*other,cell)) return;
    mCell=cell;
    AbortMove();
    mTarget=SCommandTarget(mUnit->mBuildTarget.Get());
    ReserveCell();
    Approach();
    mUnknown24=Closing;
    Wake(0,false);
}

void CUnitMeleeAttackTargetTask::OnEvent(EAiAttackerEvent event) {
    if (!mTarget.IsValid()) mUnknown24=FindTarget;
    else switch (int(event)) {
    case 0: case AIATTACKEVENT_OutOfRange: return;
    case AIATTACKEVENT_AcquiredDesiredTarget: mUnknown24=Fighting;break;
    case 8:
        if (mResultOut) *mResultOut=AIRESULT_Success;
        mUnknown24=Withdraw;
        break;
    case 9: MatchFocus();break;
    default: mUnknown24=FindTarget;break;
    }
    ResumeThread();
}
void CUnitMeleeAttackTargetTask::OnEvent(ECommandEvent event) {
    if (int(event)!=0 || !mCommand) return;
    mTarget=mCommand->mTarget;
    mUnknown24=Follow;
    ResumeThread();
}
} // namespace Moho

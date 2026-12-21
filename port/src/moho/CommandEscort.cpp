#include "CommandEscort.h"
#include "AiAttacker.h"
#include "AiNavigator.h"
#include "BoundsTree.h"
#include "CommandDestination.h"
#include "CommandEdits.h"
#include "CommandMove.h"
#include "CommandNavigation.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "UnitWeapon.h"
#include <algorithm>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
constexpr auto escorting=1LL<<UNITSTATE_Escorting;
constexpr auto busy=1LL<<UNITSTATE_EscortBusy;
bool HasPoint(const Vec& v) { return draw::CompareVectorBytes(v,Vec{})!=0; }
bool SameArea(gpg::Rect2i a,gpg::Rect2i b) {                                  // 0x6dcdf0
    return a.x0==b.x0 && a.x1==b.x1 && a.y0==b.y0 && a.y1==b.y1;
}
} // namespace

CUnitEscortTask::CUnitEscortTask(CCommandTask& parent,const SCommandTarget& target)
    : CCommandTask(parent),mParent(&parent),mTarget(target) {
    mUnit->mUnitVariable.mUnknown20|=escorting;
    if (auto* q=mUnit->mCommandQueue) {
        mCommand.Set(q->Front());
        if (auto* cmd=mCommand.Get()) cmd->Subscribe(*this);
    }
    RefreshTarget();
    if (auto* other=mEscorted.Get())
        mWaitForBuild=(other->IsBeingBuilt() || other->HasState(UNITSTATE_Upgrading)) &&
                      !other->HasUnitMotion();
    if (mUnit->HasState(UNITSTATE_Immobile) &&
        mUnit->GetUnitBlueprint()->mAI.mAttacker.mNeedUnpack && mUnit->mAttacker)
        mUnit->mAttacker->ClearTarget();
    mUnknown24=3;
}

CUnitEscortTask::~CUnitEscortTask() {
    if (!mUnit) return;
    mUnit->mUnitVariable.mUnknown20&=~(busy|escorting);
    mUnit->SetEscortTarget(nullptr);
    mUnit->mGuardState->escortPosition={};
    Unsubscribe();
    if (HasPoint(mReserved)) ReleaseCommandArea(*mUnit);
    if (auto* nav=mUnit->mNavigator) {
        if (draw::CompareVectorBytes(mUnit->GetPosition(),mUnit->mVariable.mTransform44.position))
            nav->AbortMove(true);
        UpdateCommandSpeed(*mUnit);
    }
}

void CUnitEscortTask::RefreshTarget() {
    auto* entity=mTarget.Resolve();
    auto* other=entity ? entity->AsUnit():nullptr;
    if (other && other->HasUnitMotion()) {
        mFollow=true;
        mEscorted.Set(other);
        mUnit->SetEscortTarget(other);
    }
    mPosition=mTarget.Position(false);
    mUnit->mGuardState->escortPosition=mPosition;
}

Vec CUnitEscortTask::ReservePoint() {
    if (!HasPoint(mReserved)) {
        if (auto* other=mEscorted.Get()) {
            mReserved=other->GetPosition();
            AdjustCommandDestination(*mUnit,mReserved,UnitSkirtBounds(*other),mUnit->mArmy->Flag194(),0);
        }
        auto& fp=*mUnit->GetFootprint();
        ReserveCommandArea(*mUnit,fp.Bounds(FootprintCell(fp,mReserved)),false);
    }
    return mReserved;
}

Vec CUnitEscortTask::Goal() const {
    if (auto* other=mEscorted.Get();mFollow && other && other->HasUnitMotion())
        return other->GetPosition();
    auto* cmd=mUnit->mCommandQueue ? mUnit->mCommandQueue->Front():nullptr;
    if (!cmd) return mPosition;
    auto& fp=*mUnit->GetFootprint();
    auto cell=CommandGoalCell(*cmd,*mUnit);
    return cell.Center(*mUnit->mSim->mMap,fp.mOccupancyCaps,fp.mSizeX,fp.mSizeZ);
}

bool CUnitEscortTask::Outside(float margin) const {
    float width=1;
    if (auto* other=mEscorted.Get();mFollow && other) {
        auto& fp=*other->GetFootprint();
        width=float(std::max(fp.mSizeX,fp.mSizeZ));
    }
    auto d=mUnit->GetPosition()-Goal();
    return double(width)+margin<draw::Sqrt(d.x*d.x+d.z*d.z+d.y*d.y);
}

bool CUnitEscortTask::InArea(const NavigationGoal& goal) const {
    auto p=FootprintCell(*mUnit->GetFootprint(),mUnit->GetPosition());
    auto& r=goal.area;
    // Both far edges count here, even for a single-cell goal.
    return r.x0<=p.x && p.x<=r.x1 && r.y0<=p.z && p.z<=r.y1;
}

bool CUnitEscortTask::DoneHelping() const {
    return (mUnit->mCommandQueue && mUnit->mCommandQueue->Second()) ||
           (mWaitForBuild && mEscorted.Get() && mEscorted.Get()->IsIdle());
}

Entity* CUnitEscortTask::AttackTarget() {
    auto* attacker=mUnit->mAttacker;
    if (!attacker) return nullptr;
    const auto& targets=mUnit->mGuardState->targets;
    if (targets.empty()) return nullptr;
    float radius=mUnit->GetUnitBlueprint()->mAI.mEscortDefendRadius;
    for (unsigned i=0;i<attacker->WeaponCount();++i) {
        auto* w=attacker->WeaponAt(i);
        if (!w->mEnabled) continue;
        if (auto* e=mUnit->mAttacker->ChooseTarget(*w,targets,radius,false)) {
            if (HasPoint(mReserved)) {
                mReserved={};
                ReleaseCommandArea(*mUnit);
            }
            return e;
        }
    }
    return nullptr;
}

bool CUnitEscortTask::MatchesEscortPosition(const Unit& unit) const {
    for (auto& ref:mUnit->mCommandQueue->mCommands) {
        auto* cmd=ref.Get();
        if (!cmd || cmd->mVariable.mType!=UNITCOMMAND_Escort) continue;
        auto d=cmd->mVariable.mTarget.mPosition-unit.GetPosition();
        if (d.x*d.x+d.z*d.z<1e-6f) return true;
    }
    return false;
}

void CUnitEscortTask::Attack(Entity& target) {
    auto* factory=dynamic_cast<CommandTaskFactory*>(mUnit->mSim->mCommandTasks);
    if (!factory) throw std::logic_error("escort needs command task factory");
    factory->Attack(*this,SCommandTarget(&target),nullptr);
}

void CUnitEscortTask::FollowMovement() {
    if (!mUnit->HasUnitMotion()) return;
    auto p=Goal();
    auto* other=mEscorted.Get();
    auto skirt=other ? UnitSkirtBounds(*other):gpg::Rect2f{};
    bool clamped=false;
    if (!mUnit->mUnknown9AF &&
        !AdjustCommandDestination(*mUnit,p,skirt,mUnit->mArmy->Flag194(),0)) {
        auto& bounds=mUnit->mSim->mMap->PlayableArea();
        p.x=std::min(std::max(float(bounds.x0),p.x),float(bounds.x1));
        p.z=std::min(std::max(float(bounds.y0),p.z),float(bounds.y1));
        clamped=true;
    }
    NavigationGoal next(FootprintCell(*mUnit->GetFootprint(),p));
    if (!Outside(mUnit->GetUnitBlueprint()->mAI.mEscortFollowRadius) || InArea(next)) return;
    auto* nav=mUnit->mNavigator;
    if (!nav || nav->GetStatus()==1) return;
    if ((!other || !other->HasUnitMotion()) && nav->GetStatus()!=0) return;
    if (SameArea(mLastGoal.area,next.area) && !clamped && nav->GetStatus()==2) return;
    nav->SetGoal(next,false);
    mLastGoal=next;
    UpdateCommandSpeed(*mUnit);
}

void CUnitEscortTask::BeginWork() {
    mUnit->mUnitVariable.mUnknown20|=busy;
    if (mUnit->mNavigator) mUnit->mNavigator->AbortMove(true);
}

int CUnitEscortTask::Execute() {
    auto* queue=mUnit->mCommandQueue;
    if (auto* order=mWork.Get()) {
        if (mResult==AIRESULT_Success) ConsumeCompletedOrder(*mUnit,*order);
        mWork.Set(nullptr);
    }
    if (mEscorted.Get()!=mUnit->EscortTarget()) {
        mEscorted.Set(mUnit->EscortTarget());
        if (queue && mCommand.Get() && mEscorted.Get()) {
            int index=queue->FindId(mCommand.Get()->mConstant.mId);
            if (index>=0) queue->Retarget(unsigned(index),mEscorted.Get());
        }
    }
    mUnit->mUnitVariable.mUnknown20&=~busy;
    if (mFollow) {
        auto* other=mEscorted.Get();
        if (!other || other->IsDead() || other->IsDestroyed() ||
            (other->HasState(UNITSTATE_Attached) && !other->IsBeingBuilt())) return kTaskDone;
        mPosition=other->GetPosition();
        mUnit->mGuardState->escortPosition=mPosition;
    }
    switch (mUnknown24) {
    case 0: {
        auto cell=FootprintCell(*mUnit->GetFootprint(),ReservePoint());
        CreateMoveTask(*mParent,NavigationGoal(cell),nullptr,false);
        mUnknown24=1;
        break;
    }
    case 1:
        ReleaseCommandArea(*mUnit);
        mUnknown24=3;
        break;
    case 2:
        if (Outside(mUnit->GetUnitBlueprint()->mAI.mEscortInterruptRadius)) FollowMovement();
        else mUnknown24=3;
        break;
    case 3:
        if (auto* attack=AttackTarget()) {
            BeginWork();
            Attack(*attack);
            mUnknown24=2;
        } else if (DoneHelping()) return kTaskDone;
        else FollowMovement();
        break;
    }
    return 5;
}

void CUnitEscortTask::OnEvent(ECommandEvent) {
    if (auto* cmd=mCommand.Get()) {
        mTarget=cmd->mTarget;
        RefreshTarget();
    }
}

CCommandTask* CommandTaskFactory::Escort(CCommandTask& parent,const SCommandTarget& target) {
    return new CUnitEscortTask(parent,target);
}
} // namespace Moho

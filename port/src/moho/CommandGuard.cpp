#include "CommandGuard.h"
#include "AiAttacker.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CommandDestination.h"
#include "CommandEdits.h"
#include "CommandGroups.h"
#include "CommandMove.h"
#include "CommandNavigation.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "EntityScript.h"
#include "EntitySpatial.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "NavigationRoute.h"
#include "PathSearch.h"
#include "RotationMath.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "UnitWeapon.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
constexpr auto guarding=1LL<<UNITSTATE_Guarding;
constexpr auto busy=1LL<<UNITSTATE_GuardBusy;
// 0x1097ec0 initializes 0x15a0514 to positive zero on all three axes.
// The game compares bytes, so negative zero still counts as a point.
bool HasPoint(const Vec& v) { return draw::CompareVectorBytes(v,Vec{})!=0; }
} // namespace

CUnitGuardTask::CUnitGuardTask(CCommandTask& parent,const SCommandTarget& target)
    : CCommandTask(parent),mParent(&parent),mTarget(target) {
    mUnit->mUnitVariable.mUnknown20|=guarding;
    if (auto* q=mUnit->mCommandQueue) {
        mCommand.Set(q->Front());
        if (auto* cmd=mCommand.Get()) cmd->Subscribe(*this);
    }
    RefreshTarget();
    auto* guarded=mGuarded.Get();
    if (guarded && (guarded->IsBeingBuilt() || guarded->HasState(UNITSTATE_Upgrading)) &&
        !guarded->HasCategory("FACTORY") && !guarded->HasCategory("SHIELD") &&
        !guarded->HasCategory("SILO") && !guarded->HasUnitMotion()) mWaitForBuild=true;
    if (mUnit->HasState(UNITSTATE_Immobile) &&
        mUnit->GetUnitBlueprint()->mAI.mAttacker.mNeedUnpack && mUnit->mAttacker)
        mUnit->mAttacker->ClearTarget();
    mUnknown24=3;
    if (mFerryFactory || mUnit->HasCategory("NOFORMATION")) return;
    if (mUnit->HasCategory("FACTORY") && !mUnit->HasUnitMotion()) mFactory=true;
    else if (mUnit->HasCategory("ENGINEER") && guarded) {
        if (guarded->HasCategory("ENGINEER")) mEngineerTeam=true;
        else if (guarded->HasCategory("FACTORY")) {
            mUnknown24=0;
            mEngineerFactory=true;
        }
    }
}

CUnitGuardTask::~CUnitGuardTask() {
    if (!mUnit) return;
    mUnit->mUnitVariable.mUnknown20&=~(busy|guarding);
    mUnit->SetGuardTarget(nullptr);
    mUnit->mGuardState->position=Vec{};
    Unsubscribe();
    if (mUnit->mBuilder) mUnit->mBuilder->ClearSites();
    if (HasPoint(mReserved)) ReleaseCommandArea(*mUnit);
    if (auto* agent=mUnit->mNavigationAgent) agent->SetSpeedScale(1);
    if (auto* nav=mUnit->mNavigator) {
        if (draw::CompareVectorBytes(mUnit->GetPosition(),mUnit->mVariable.mTransform44.position))
            nav->AbortMove(true);
        UpdateCommandSpeed(*mUnit);
    }
}

void CUnitGuardTask::RefreshTarget() {
    auto* entity=mTarget.Resolve();
    auto* guarded=entity ? entity->AsUnit():nullptr;
    if (guarded && (guarded->HasUnitMotion() || !mUnit->HasCategory("REBUILDER"))) {
        mFollow=true;
        mGuarded.Set(guarded);
        if (mUnit->HasCategory("TRANSPORTATION")) {
            if (guarded->HasCategory("FACTORY") && guarded->mBuilder && !guarded->HasUnitMotion())
                mFerryFactory=true;
            else if (guarded->HasCategory("TRANSPORTATION") || guarded->HasCategory("FERRYBEACON"))
                mFerryTarget=true;
        }
        mUnit->SetGuardTarget(guarded);
    }
    mPosition=mTarget.Position(false);
    mUnit->mGuardState->position=mPosition;
}

Unit* CUnitGuardTask::FactoryLeader(Unit* unit,UnitSet& visited) const {
    while (unit && unit->mCommandQueue) {
        auto** pos=visited.LowerBound(unit);
        if (pos!=visited.mMembers.end() && *pos==unit) break;
        unsigned total=0;
        unsigned count=unit->mCommandQueue->CountFactoryOrders(total);
        if ((unit==mUnit && count) || count>1 ||
            (count && unit->mUnitVariable.mFlags68[8]) || int(total)>1) return unit;
        visited.Insert(unit);
        unit=unit->GuardTarget();
    }
    return mUnit;
}

Vec CUnitGuardTask::EngineerGoal() {
    auto* guarded=mGuarded.Get();
    if (HasPoint(mReserved) || !guarded) return mReserved;
    auto& physics=guarded->GetUnitBlueprint()->mPhysics;
    auto p=guarded->GetPosition();
    auto delta=p-mUnit->GetPosition();
    float distance=float(draw::Sqrt(delta.z*delta.z+delta.x*delta.x));
    float half=std::max(physics.mSkirtSizeX,physics.mSkirtSizeZ)*.5f;
    float range=mUnit->GetAttributes().mValues[18];
    mReserved=mUnit->GetPosition();
    if (range<distance-half) {
        draw::Normalize(delta);
        mReserved=p-delta*((half-1.f)+range);
    }
    return mReserved;
}

Vec CUnitGuardTask::RebuildGoal() {
    if (HasPoint(mReserved)) return mReserved;
    Vec point{};
    float best=std::numeric_limits<float>::infinity();
    auto commands=mUnit->mCommandQueue->mCommands;
    for (auto& ref:commands) {
        auto* cmd=ref.Get();
        if (!cmd || cmd->mVariable.mType!=UNITCOMMAND_Guard) continue;
        auto delta=cmd->mTarget.Position(false)-mUnit->GetPosition();
        double d=draw::Sqrt(delta.z*delta.z+delta.x*delta.x);
        if (d<best) {
            point=cmd->mTarget.Position(false);
            best=float(d);
        }
    }
    if (HasPoint(point)) {
        mReserved=point;
        AdjustCommandDestination(*mUnit,mReserved,{},mUnit->mArmy->Flag194(),0);
        auto& fp=*mUnit->GetFootprint();
        auto cell=FootprintCell(fp,mReserved);
        ReserveCommandArea(*mUnit,fp.Bounds(cell),false);
    }
    return mReserved;
}

Vec CUnitGuardTask::Goal() {
    if (auto* guarded=mGuarded.Get();mFollow && guarded)
        return mUnit->HasCategory("ENGINEER") ? EngineerGoal():guarded->GetPosition();
    if (mUnit->mBuilder && mUnit->HasCategory("REBUILDER")) return RebuildGoal();
    if (auto* q=mUnit->mCommandQueue) {
        if (auto* cmd=q->Front()) {
            auto& fp=*mUnit->GetFootprint();
            auto cell=CommandGoalCell(*cmd,*mUnit);
            return cell.Center(*mUnit->mSim->mMap,fp.mOccupancyCaps,fp.mSizeX,fp.mSizeZ);
        }
    }
    return mPosition;
}

bool CUnitGuardTask::Outside(float margin) {
    float width=1;
    if (auto* guarded=mGuarded.Get();mFollow && guarded) {
        const auto& fp=*guarded->GetFootprint();
        width=float(std::max(fp.mSizeX,fp.mSizeZ));
    }
    auto d=mUnit->GetPosition()-Goal();
    return double(width)+margin<draw::Sqrt(d.x*d.x+d.z*d.z+d.y*d.y);
}

bool CUnitGuardTask::DoneHelping() const {
    if ((!mUnit->HasCategory("ENGINEER") && !mUnit->HasCategory("POD")) ||
        mUnit->HasCategory("REBUILDER")) return false;
    if (mUnit->mCommandQueue && mUnit->mCommandQueue->Second()) return true;
    return mWaitForBuild && mGuarded.Get() && mGuarded.Get()->IsIdle();
}

namespace {
using Cell=SOCellPos;
bool Same(Cell a,Cell b) { return a.x==b.x && a.z==b.z; }
float DistanceSq(Cell a,Cell b) {
    float x=float(a.x-b.x),z=float(a.z-b.z);
    return x*x+z*z;
}
Cell ToCell(float x,float z) {
    auto narrow=[](float v) {
        return std::int16_t(v>=-0x1p31f && v<0x1p31f ? int(v):0);
    };
    return {narrow(x),narrow(z)};
}
bool Moving(const NavigationAgent& agent) { return agent.mUnknown28<=1 || agent.mUnknown28==4; }
} // namespace

void CUnitGuardTask::ReleasePoint() {
    if (HasPoint(mReserved)) {
        mReserved={};
        ReleaseCommandArea(*mUnit);
    }
}

void CUnitGuardTask::FollowMovement() {
    auto* agent=mUnit->mNavigationAgent;
    auto* nav=mUnit->mNavigator;
    if (!mUnit->HasUnitMotion() || !agent || !nav) return;
    auto* guarded=mGuarded.Get();
    auto* other=mFollow && guarded ? guarded->mNavigationAgent:nullptr;
    float radius=agent->mRadius+5.f;
    if (other) radius+=other->mRadius;
    float radiusSq=radius*radius;
    auto group=agent->mGroup.lock();
    if (group) {
        if (other && other->mSteering.mMaxSpeed<agent->mSteering.mMaxSpeed) {
            auto delta=mUnit->GetPosition()-guarded->GetPosition();
            float d=delta.x*delta.x+delta.z*delta.z;
            if (d<radiusSq) agent->SetSpeedScale(other->mSteering.mMaxSpeed/agent->mSteering.mMaxSpeed);
            else if (d>radiusSq+100) agent->SetSpeedScale(1);
        }
        if (mUnit->mUnknown9AF) {
            LeaveCommandGroup(*mUnit);
            group.reset();
        } else if (group->mLeader!=agent) {
            if (auto* leader=group->mLeader) {
                auto p=leader->mGoalCell;
                if (!Same(p,agent->mGoalCell)) nav->SetGoalXZ({float(p.x),float(p.z)},false);
                return;
            }
            if (group->mFlags&1) return;
        }
    }
    if (mUnit->HasCategory("ENGINEER") && guarded) {
        const auto& current=guarded->GetPosition();
        bool changed=draw::CompareVectorBytes(current,guarded->mVariable.mTransform44.position)!=0;
        auto delta=((changed && HasPoint(mReserved))?mReserved:mUnit->GetPosition())-current;
        if (draw::Sqrt(delta.x*delta.x+delta.z*delta.z)<mUnit->GetAttributes().mValues[18]) return;
        ReleasePoint();
    }
    Vec goal=Goal();
    auto cell=ToCell(goal.x,goal.z);
    if (!Same(agent->mGoalCell,{-1,-1}) && DistanceSq(agent->mGoalCell,cell)<radiusSq) return;
    if (other && !mUnit->mUnknown9AF && !mUnit->HasCategory("INSIGNIFICANTUNIT") &&
        Moving(*other) && !Same(other->mGoalCell,{-1,-1})) {
        cell=other->mGoalCell;
        goal.x=float(cell.x);
        goal.z=float(cell.z);
    }
    if ((!guarded || !guarded->HasUnitMotion()) && nav->GetStatus()!=0) return;
    SCoordsVec2 dir{};
    if (other) dir=other->mDirection;
    else {
        const auto& q=(guarded ? guarded:mUnit)->GetTransform().rotation;
        dir={(q.z*q.x+q.w*q.y)*2,1-(q.x*q.x+q.y*q.y)*2};
    }
    if (!mUnit->mUnknown9AF) {
        float offset=radius-1;
        Cell behind=ToCell(goal.x-dir.x*offset,goal.z-dir.z*offset);
        if (AdjustPathPair(*mSim,mUnit->mUnitVariable.mPathMove,cell,behind,20,254)) cell=behind;
    }
    auto prior=nav->GoalCell();
    if (Same(cell,prior) || DistanceSq(cell,prior)<radiusSq) return;
    if (group) {
        if (auto route=group->mState.mRoute.lock()) {
            auto start=agent->mCell;
            RetargetRoute(*route,{float(cell.x),float(cell.z)},start);
        }
    }
    nav->SetGoalXZ({float(cell.x),float(cell.z)},false);
    mLastCell=cell;
    float heading=float(draw::Atan2(dir.x,dir.z));
    if (group) group->mState.mUnknown44=heading;
    else agent->mHeading=heading;
    UpdateCommandSpeed(*mUnit);
}

void CUnitGuardTask::BeginWork() {
    mUnit->mUnitVariable.mUnknown20|=busy;
    if (mUnit->mNavigator) mUnit->mNavigator->AbortMove(true);
}

namespace {
bool Damaged(const Entity& entity) {
    auto& hp=entity.mVariable.mUnknown1C;
    return hp[0]<hp[1];
}
bool ShieldDamaged(Unit& unit) {
    auto* focus=unit.mBuildTarget.Get();
    return unit.HasCategory("SHIELD") && focus && Damaged(*focus);
}
bool SiloWork(Unit& unit) {
    return !unit.mUnitVariable.mFlags68[3] && unit.mSiloBuild &&
           unit.HasState(UNITSTATE_SiloBuildingAmmo);
}
bool AssistConstruction(Unit& unit) {
    return Damaged(unit) && unit.IsBeingBuilt() &&
           (!unit.HasUnitMotion() || unit.HasCategory("NEEDMOBILEBUILD")) &&
           !unit.HasCategory("UPGRADEMODULE");
}
RUnitBlueprint* Product(CUnitCommand& order) {
    auto ref=gpg::REF_MakeDynamic(order.mConstant.mBlueprint);
    auto cast=gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<RUnitBlueprint>());
    return static_cast<RUnitBlueprint*>(cast.mObj);
}
} // namespace

CommandTaskFactory& CUnitGuardTask::Factory() const {
    auto* factory=dynamic_cast<CommandTaskFactory*>(mUnit->mSim->mCommandTasks);
    if (!factory) throw std::logic_error("guard needs command task factory");
    return *factory;
}

void CUnitGuardTask::FactoryWork() {
    auto* guarded=mGuarded.Get();
    if (!guarded || mUnit->HasState(UNITSTATE_Building) || mUnit->HasState(UNITSTATE_Repairing)) return;
    for (auto& ref:mUnit->mCommandQueue->mCommands) {
        auto* cmd=ref.Get();
        if (!cmd) continue;
        auto type=cmd->mVariable.mType;
        if (type!=UNITCOMMAND_BuildFactory && type!=UNITCOMMAND_Upgrade) continue;
        auto* bp=Product(*cmd);
        if (!bp) continue;
        mWork.Set(cmd);
        if (type==UNITCOMMAND_BuildFactory) Factory().FactoryBuild(*this,*bp,cmd,nullptr);
        else Factory().Upgrade(*this,*bp);
        return;
    }
    auto* queue=guarded->mCommandQueue;
    if (!queue) return;
    for (unsigned i=0;i<queue->mCommands.size();++i) {
        auto* cmd=queue->At(i);
        if (!cmd || cmd->mVariable.mType!=UNITCOMMAND_BuildFactory) continue;
        if (i==0 && cmd->mVariable.mUnknown64<2 &&
            (queue->mCommands.size()>=2 || !guarded->mUnitVariable.mFlags68[8])) continue;
        auto* bp=Product(*cmd);
        if (!bp || !mUnit->CanBuild(*bp)) continue;
        ConsumeCompletedOrder(*guarded,*cmd);
        Factory().FactoryBuild(*this,*bp,nullptr,mGuarded.Get());
        return;
    }
}

Entity* CUnitGuardTask::AttackTarget() {
    auto* attacker=mUnit->mAttacker;
    if (!attacker || mEngineerFactory || mEngineerTeam) return nullptr;
    auto* guarded=mGuarded.Get();
    if (!mUnit->mUnknown9AF && mFollow && guarded && guarded->mNavigationAgent &&
        Moving(*guarded->mNavigationAgent)) return nullptr;
    float radius=mUnit->GetUnitBlueprint()->mAI.mGuardScanRadius;
    const auto& targets=mUnit->mGuardState->targets;
    if (targets.empty()) return nullptr;
    for (unsigned i=0;i<attacker->WeaponCount();++i) {
        auto* w=attacker->WeaponAt(i);
        if (!w->mEnabled) continue;
        if (auto* e=mUnit->mAttacker->ChooseTarget(*w,targets,radius,false)) {
            ReleasePoint();
            return e;
        }
    }
    return nullptr;
}

const RUnitBlueprint* CUnitGuardTask::RebuildTarget(Cell& cell) {
    auto* builder=mUnit->mBuilder;
    if (!builder || !mUnit->HasCategory("REBUILDER")) return nullptr;
    auto* bp=builder->NearestSite(cell);
    if (bp) builder->RemoveSite(cell);
    return bp;
}

Entity* CUnitGuardTask::ReclaimTarget() {
    auto* guarded=mGuarded.Get();
    if (!mFollow || !guarded || !mUnit->mBuilder || !mUnit->HasCategory("RECLAIM") ||
        !guarded->HasState(UNITSTATE_Reclaiming)) return nullptr;
    return guarded->mBuildTarget.Get();
}

bool CUnitGuardTask::MatchesGuardPosition(Unit& unit) const {
    auto commands=mUnit->mCommandQueue->mCommands;
    for (auto& ref:commands) {
        auto* cmd=ref.Get();
        if (!cmd || cmd->mVariable.mType!=UNITCOMMAND_Guard) continue;
        Vec d=cmd->mVariable.mTarget.mPosition-unit.GetPosition();
        if (d.x*d.x+d.z*d.z<1e-6f) return true;
    }
    return false;
}

Unit* CUnitGuardTask::SupportTarget() {
    bool rebuilder=mUnit->HasCategory("REBUILDER");
    if (!rebuilder && !(mUnit->GetAttributes().mCommandCaps&RULEUCC_Repair)) return nullptr;
    auto* guarded=mGuarded.Get();
    if (mFollow && guarded) {
        if (guarded->mNavigationAgent && Moving(*guarded->mNavigationAgent)) return nullptr;
        auto& bp=*guarded->GetUnitBlueprint();
        if (bp.mAir.mCanFly && guarded->HasState(UNITSTATE_Attacking) &&
            guarded->mVariable.mLayer==LAYER_Air) return nullptr;
        bool shield=TestEntityMethod(*guarded,"ShieldIsOn");
        if (Damaged(*guarded) || guarded->mVariable.mUnknown64<1) {
            if (guarded->IsBeingBuilt()) {
                if (!guarded->HasState(UNITSTATE_HasEngineerBuilding) ||
                    mUnit->HasCategory("INSIGNIFICANTUNIT")) return guarded;
            } else if (!guarded->HasState(UNITSTATE_BeingRepaired) &&
                       guarded->GetAttributes().mUnknownB6) return guarded;
        }
        if (bp.mPhysics.mFuelUseTime>1 && guarded->mUnitVariable.mUnknown2C[0]<1) return guarded;
        if (shield && ShieldDamaged(*guarded)) return guarded;
        auto* focus=guarded->mBuildTarget.Get();
        if (focus && !guarded->HasState(UNITSTATE_Reclaiming)) {
            if (auto* other=focus->AsUnit()) {
                if (other->mArmy!=mUnit->mArmy || SiloWork(*other) ||
                    (Damaged(*other) && other->IsBeingBuilt() && !AssistConstruction(*other)))
                    return other;
            }
        }
        return SiloWork(*guarded) ? guarded:nullptr;
    }
    if (mEngineerTeam || mEngineerFactory) return nullptr;
    gpg::fastvector_n<SpatialHit,20> hits;
    float range=mUnit->GetUnitBlueprint()->mAI.mGuardScanRadius;
    mUnit->mSim->mOccupancy->QuerySphere({mPosition,range},0x100,hits);
    float best=std::numeric_limits<float>::infinity();
    Unit* result=nullptr;
    for (auto& hit:hits) {
        auto* unit=hit.entity->AsUnit();
        if (!unit || unit->IsDead() || unit==mUnit ||
            !WithinMap(*unit->mSim->mMap,unit->GetPosition(),1,mUnit->mArmy->Flag194()) ||
            draw::CompareVectorBytes(unit->GetPosition(),unit->mVariable.mTransform44.position) ||
            unit->mVariable.mLayer==LAYER_Air) continue;
        auto* focus=unit->mBuildTarget.Get();
        if (rebuilder) {
            if (!MatchesGuardPosition(*unit)) continue;
            if (!unit->IsBeingBuilt() && !Damaged(*unit) && !ShieldDamaged(*unit)) {
                if (auto* child=focus ? focus->AsUnit():nullptr) unit=child;
                else if (!unit->HasState(UNITSTATE_SiloBuildingAmmo)) continue;
            }
        } else {
            if (unit->mArmy!=mUnit->mArmy && mUnit->mArmy->AllianceTo(unit->mArmy)!=ALLIANCE_Ally)
                continue;
            if (unit->IsBeingBuilt()) continue;
            if (!Damaged(*unit)) {
                if (!focus || unit->HasState(UNITSTATE_Reclaiming)) continue;
                unit=focus->AsUnit();
                if (!unit || !AssistConstruction(*unit) || unit->mUnitVariable.mFlags68[3]) continue;
            }
        }
        auto d=mUnit->GetPosition()-unit->GetPosition();
        float distance=d.z*d.z+d.y*d.y+d.x*d.x;
        if (distance<best) {
            result=unit;
            best=distance;
        }
    }
    mUnit->SetGuardTarget(result && result->IsBeingBuilt()?result->mRelatedUnit.Get():nullptr);
    return result;
}

void CUnitGuardTask::StartSupport(Unit& unit) {
    bool shield=TestEntityMethod(unit,"ShieldIsOn");
    if (mUnit->mArmy->AllianceTo(unit.mArmy)!=ALLIANCE_Ally) {
        Factory().Capture(*this,SCommandTarget(&unit));
    } else if (Damaged(unit) || (shield && ShieldDamaged(unit))) {
        if (unit.IsBeingBuilt()) mUnit->SetGuardTarget(unit.mRelatedUnit.Get());
        Factory().Repair(*this,unit);
    }
}

int CUnitGuardTask::Execute() {
    auto* queue=mUnit->mCommandQueue;
    if (auto* order=mWork.Get()) {
        if (mResult==AIRESULT_Success) ConsumeCompletedOrder(*mUnit,*order);
        mWork.Set(nullptr);
    }
    if (mGuarded.Get()!=mUnit->GuardTarget()) {
        mGuarded.Set(mUnit->GuardTarget());
        if (queue && mCommand.Get() && mGuarded.Get()) {
            int index=queue->FindId(mCommand.Get()->mConstant.mId);
            if (index>=0) queue->Retarget(unsigned(index),mGuarded.Get());
        }
    }
    mUnit->mUnitVariable.mUnknown20&=~busy;
    auto* guarded=mGuarded.Get();
    if (mFollow && (!guarded || guarded->IsDead() || guarded->IsDestroyed() ||
        (guarded->HasState(UNITSTATE_Attached) && !guarded->IsBeingBuilt()))) return kTaskDone;
    if (mFactory) {
        // Resolve a chain of assisting factories once per wake. A cycle falls back to the owner.
        UnitSet visited;
        guarded=FactoryLeader(mUnit,visited);
        mGuarded.Set(guarded);
    }
    if (mFollow && guarded) {
        mPosition=guarded->GetPosition();
        mUnit->mGuardState->position=mPosition;
    }
    auto& ai=mUnit->GetUnitBlueprint()->mAI;
    switch (mUnknown24) {
    case 0:
        if (auto point=EngineerGoal();HasPoint(point)) CreateMoveWithinTask(*mParent,point,1);
        mUnknown24=1;
        break;
    case 1:
        ReleaseCommandArea(*mUnit);
        mUnknown24=3;
        break;
    case 2:
        if (Outside(ai.mGuardScanRadius*.5f)) FollowMovement();
        else mUnknown24=3;
        break;
    case 3: {
        if (mFerryFactory || (mFerryTarget && guarded && guarded->HasCategory("FERRYBEACON"))) {
            BeginWork();
            Factory().GuardFerry(*mParent,guarded);
            break;
        }
        if (mFactory) {
            BeginWork();
            FactoryWork();
            break;
        }
        Unit* support=nullptr;
        Entity* attack=nullptr;
        if (ai.mRepairBeforeAttack) {
            support=SupportTarget();
            if (!support) attack=AttackTarget();
        } else {
            attack=AttackTarget();
            if (!attack) support=SupportTarget();
        }
        Cell cell{};
        if (support) {
            BeginWork();
            StartSupport(*support);
        } else if (attack) {
            BeginWork();
            Factory().Attack(*this,SCommandTarget(attack),nullptr);              // 0x6e3800
            mUnknown24=2;
        } else if (auto* bp=RebuildTarget(cell)) {
            mReserved={};
            BeginWork();
            auto& fp=bp->mFootprint;
            Vec at=cell.Center(*mSim->mMap,fp.mOccupancyCaps,fp.mSizeX,fp.mSizeZ);
            Factory().MobileBuild(*this,const_cast<RUnitBlueprint&>(*bp),at,{1,0,0,0},{}); // 0x6e3880
        } else if (auto* reclaim=ReclaimTarget()) {
            BeginWork();
            Factory().Reclaim(*this,SCommandTarget(reclaim));                   // 0x6e3920
        } else if (DoneHelping()) return kTaskDone;
        else FollowMovement();
        break;
    }
    }
    return (mEngineerTeam || mEngineerFactory) && mGuarded.Get() ? 1:7;
}

CCommandTask* CommandTaskFactory::Guard(CCommandTask& parent,const SCommandTarget& target) {
    return new CUnitGuardTask(parent,target);
}

void CUnitGuardTask::OnEvent(ECommandEvent) {
    if (auto* cmd=mCommand.Get()) {
        mTarget=cmd->mTarget;
        RefreshTarget();
    }
}
} // namespace Moho

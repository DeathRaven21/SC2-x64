#include "CommandPatrol.h"
#include "AiAttacker.h"
#include "AiNavigator.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CommandNavigation.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "EntityDB.h"
#include "EntitySpatial.h"
#include "NavigationAgent.h"
#include "Prop.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include "../gpg/FloatMath.h"
#include <algorithm>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

bool PatrolOrder(EUnitCommandType type) {
    return type==UNITCOMMAND_Patrol || type==UNITCOMMAND_FormPatrol;
}

Vec PositionCopy(const Vec& p) {
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
}

// 0x10734f0. Quarter turn about the vertical, stored as a scalar-first
// quaternion. Its rounded coefficients matter even for axis-aligned paths.
const draw::Rotation& QuarterTurn() {
    constexpr float angle=.7853981852531433f;
    static const draw::Rotation result{float(draw::Cosine(angle)),0,float(draw::Sine(angle)),0};
    return result;
}

Entity* FormationTarget(Unit& unit,const CUnitCommand& cmd) {
    if (unit.mNavigator && unit.mNavigator->IsMoving()) return nullptr;
    if (cmd.mUnits.mMembers.size()<=1) return nullptr;
    const auto& ai=unit.GetUnitBlueprint()->mAI;
    float radius=ai.mGuardReturnRadius;
    auto& anchor=unit.mGuardState->position;
    if (draw::CompareVectorBytes(anchor,{})==0) {
        anchor=unit.GetPosition();
        radius+=ai.mGuardScanRadius;
    }
    Vec p=anchor;
    for (auto* entity:cmd.mUnits.mMembers) {
        auto* other=entity ? entity->AsUnit() : nullptr;
        if (!other || other==&unit || !other->HasState(UNITSTATE_Attacking) || !other->mAttacker)
            continue;
        const auto& target=other->mAttacker->DesiredTarget();
        if (!target.IsValid()) continue;
        auto* e=target.mEntity.Get();
        if (!e) continue;
        auto& t=e->mVariable.mTransform28.position;
        float x=p.x-t.x,z=p.z-t.z;
        if (radius*radius>x*x+z*z) return e;
    }
    return nullptr;
}

// 0x6edb40. Reject moving candidates only if the previous and current
// positions differ. A stationary ally under construction has a separate
// engineer test in place of the ninety-percent health cutoff.
bool UnitWeight(Unit& owner,Unit& unit,bool repair,float& weight) {
    if (&unit==&owner) return false;
    const auto& v=unit.mVariable;
    if (draw::CompareVectorBytes(v.mTransform28.position,v.mTransform44.position)!=0 &&
        (unit.HasState(UNITSTATE_Moving) || unit.HasState(UNITSTATE_Teleporting) ||
         unit.HasState(UNITSTATE_Attached))) return false;
    auto alliance=owner.mArmy->AllianceTo(unit.mArmy);
    if (alliance==ALLIANCE_Neutral) return false;
    if (alliance==ALLIANCE_Enemy) {
        if (!unit.HasCategory("RECLAIMABLE") || v.mLayer==LAYER_Air) return false;
        weight=2;
        return true;
    }
    if (!repair || unit.HasState(UNITSTATE_BeingReclaimed) ||
        unit.HasState(UNITSTATE_BeingRepaired)) return false;
    const float hp=v.mUnknown1C[0],maximum=v.mUnknown1C[1];
    if (unit.IsBeingBuilt()) {
        if (unit.HasState(UNITSTATE_HasEngineerBuilding)) return false;
    } else if (hp>=maximum*.9f) return false;
    long double missing=1-static_cast<long double>(hp)/maximum;
    long double scale=static_cast<long double>(unit.mUnitVariable.mUnknown18)*.00002;
    weight=float(1-scale*missing);
    return true;
}
} // namespace

CUnitPatrolTask::CUnitPatrolTask(CCommandTask& parent,const NavigationGoal& goal,bool aggressive)
    : CCommandTask(parent),mParent(&parent),mGoal(goal),mAggressive(aggressive) {}

CUnitPatrolTask::~CUnitPatrolTask() {
    Listener<ECommandEvent>::Unsubscribe();
    if (!mUnit) return;                                                       // blank archive record
    if (auto* nav=mUnit->mNavigator) {
        Listener<EAiNavigatorEvent>::Unsubscribe();
        nav->SetMoving(false);
        if (mUnit->mNavigationAgent && mUnit->mNavigationAgent->mUnknown28<4)
            nav->AbortMove(true);
    }
    mUnit->mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_NeedToTerminateTask);
    mUnit->mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_Patrolling);
    mUnit->mGuardState->position={};
}

void CUnitPatrolTask::RebuildBox() {
    auto radius=mUnit->GetUnitBlueprint()->mAI.mGuardScanRadius;
    auto& queue=*mUnit->mCommandQueue;
    auto* first=queue.Front();
    auto* last=queue.Back();
    auto center=[&](CUnitCommand& command) {
        auto& footprint=*mUnit->GetFootprint();
        return CommandGoalCell(command,*mUnit).Center(*mUnit->mSim->mMap,
            footprint.mOccupancyCaps,footprint.mSizeX,footprint.mSizeZ);
    };
    Vec end=center(*mCommand);
    Vec start=PatrolOrder(queue.mLastType) && last && last!=first &&
              PatrolOrder(last->mVariable.mType) ? center(*last) : mUnit->GetPosition();
    Vec delta{end.x-start.x,0,end.z-start.z};
    auto length=draw::Sqrt(delta.z*delta.z+delta.y*delta.y+delta.x*delta.x);
    if (length<.001f) delta={0,0,1};
    else draw::Normalize(delta);
    mBox.center={(end.x+start.x)*.5f,start.y*2*.5f,(end.z+start.z)*.5f};
    mBox.axis[0]=QuarterTurn().Rotate(delta);
    mBox.axis[1]={0,1,0};
    mBox.axis[2]=delta;
    mBox.extent={radius,100.f,radius+float(length)*.5f};
}

bool CUnitPatrolTask::WithinGoal() const {
    auto area=mGoal.area;
    if (mNavigating) {
        auto f=draw::Ceil(mUnit->mGuardState->goalMargin);
        unsigned margin=f>=-0x1p31 && f<0x1p31 ? unsigned(int(f)) : 0x80000000u;
        area.x0=int(unsigned(area.x0)-margin);
        area.y0=int(unsigned(area.y0)-margin);
        area.x1=int(unsigned(area.x1)+margin);
        area.y1=int(unsigned(area.y1)+margin);
    }
    auto cell=FootprintCell(*mUnit->GetFootprint(),mUnit->GetPosition());
    return area.x0<=cell.x && cell.x<=area.x1 && area.y0<=cell.z && cell.z<=area.y1;
}

Entity* CUnitPatrolTask::AttackTarget() {
    auto* attacker=mUnit->mAttacker;
    if (!attacker) return nullptr;
    gpg::managed_fastvector_n<ScopedWeakPtr<Entity>,20> candidates;
    for (const auto& weak:mUnit->mGuardState->targets) {
        auto* e=weak.Get();
        if (!e || e->mVariable.mUnknown115 || e->mUnknown1A1 || !e->mSpatial) continue;
        auto* shape=e->mSpatial->collision.get();
        float depth=0;
        if (shape && shape->IntersectBox(mBox,depth)) {
            ScopedWeakPtr<Entity> candidate(e);
            candidates.InsertRange(candidates.end(),&candidate,&candidate+1);
        }
    }
    if (candidates.empty() && mNavigating && mUnit->mCommandQueue) {
        auto* front=mUnit->mCommandQueue->Front();
        if (front && front->mVariable.mType==UNITCOMMAND_FormPatrol)
            return FormationTarget(*mUnit,*mCommand);
    }
    for (unsigned i=0;i<attacker->WeaponCount();++i) {
        auto* w=attacker->WeaponAt(i);
        if (w->mEnabled && w->mBlueprint->mAutoInitiateAttackOnPatrol) {
            float radius=gpg::LoadX87(mUnit->GetUnitBlueprint()->mAI.mGuardScanRadius);
            if (auto* e=attacker->ChooseTarget(*w,candidates,radius,false)) return e;
        }
    }
    return nullptr;
}

Entity* CUnitPatrolTask::SupportTarget(Vec position) {
    if (!mUnit->HasCategory("PATROLHELPER")) return nullptr;
    if (mAggressive && (mUnit->HasCategory("COMMAND") || mUnit->HasCategory("SUBCOMMANDER")))
        return nullptr;
    gpg::fastvector_n<SpatialHit,20> hits;
    mUnit->mSim->mOccupancy->QueryRadius(position,mUnit->GetAttributes().mValues[17],0x300,hits);
    auto& army=*mUnit->mArmy;
    auto& a=army.mVariable;
    float cx=a.mPoint164.x+a.mPoint174.x,cz=a.mPoint164.y+a.mPoint174.y;
    float best=std::numeric_limits<float>::infinity();                       // 0x1073780
    Entity* result=nullptr;
    bool repair=(mUnit->GetAttributes().mCommandCaps&RULEUCC_Repair)!=0;
    for (auto& hit:hits) {
        auto* e=hit.entity;
        auto* unit=e->AsUnit();
        auto* prop=e->AsProp();
        float weight=1;
        if (unit && !unit->IsDead()) {
            if (!UnitWeight(*mUnit,*unit,repair,weight)) continue;
        } else {
            if (!prop || !(mUnit->GetAttributes().mCommandCaps&RULEUCC_Reclaim) ||
                !prop->HasCategory("RECLAIMABLE") || mReclaimed.Contains(prop)) continue;
        }
        const auto& p=e->mVariable.mTransform28.position;
        if (!WithinMap(*e->mSim->mMap,p,1,army.Flag194())) continue;
        if (army.GetNoRushTicks()>0) {
            float x=cx-p.x,z=cz-p.z;
            if (draw::Sqrt(z*z+x*x)>a.mUnknown170) continue;
        }
        auto delta=position-p;
        float score=(delta.z*delta.z+delta.y*delta.y+delta.x*delta.x)*weight;
        if (best>score) {
            best=score;
            result=e;
        }
    }
    return result;
}

void CUnitPatrolTask::Begin() {
    mUnit->mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Patrolling;
    mCommand=mUnit->mCommandQueue->Front();
    mCommand->Subscribe(*this);
    mReclaimed.Link().MoveToTailOf(&mUnit->mSim->mEntities->mEntitySets);
    if (auto* nav=mUnit->mNavigator) {
        nav->Subscribe(*this);
        UpdateCommandSpeed(*mUnit);
    }
    if (mUnit->HasState(UNITSTATE_Immobile) &&
        mUnit->GetUnitBlueprint()->mAI.mAttacker.mNeedUnpack && mUnit->mAttacker)
        mUnit->mAttacker->ClearTarget();
    RebuildBox();
    mUnknown24=1;
}

bool CUnitPatrolTask::Interrupt() {
    auto* nav=mUnit->mNavigator;
    auto* target=AttackTarget();
    bool attacking=target!=nullptr;
    if (!target) target=SupportTarget(PositionCopy(mUnit->GetPosition()));
    if (!target) return false;
    auto* factory=dynamic_cast<CommandTaskFactory*>(mUnit->mSim->mCommandTasks);
    if (!factory) throw std::logic_error("patrol needs command task factory");
    nav->SetMoving(true);
    mNavigating=false;
    if (attacking) factory->Attack(*mParent,SCommandTarget(target),nullptr);
    else if (auto* unit=target->AsUnit();unit && mUnit->mArmy->AllianceTo(target->mArmy)==ALLIANCE_Ally)
        factory->Repair(*mParent,*unit);
    else {
        mReclaimed.Insert(target);
        factory->Reclaim(*mParent,SCommandTarget(target));
    }
    return true;
}

int CUnitPatrolTask::Execute() {
    auto* nav=mUnit->mNavigator;
    if (!nav) return kTaskDone;
    ++mTicks;
    if (!mUnknown24) {
        Begin();
        return 1;
    }
    if (mUnknown24==1) {
        if (Interrupt()) {
            mDone=false;
            auto point=mGoal.PointFor(*mUnit);
            const auto& pos=mUnit->GetPosition();
            float x=pos.x-point.x,z=pos.z-point.y;
            float distanceSquared=z*z+x*x;
            if (mDistanceSquared>distanceSquared) {
                mDistanceSquared=distanceSquared;
                mUnit->mGuardState->position=PositionCopy(pos);
            }
            return 1;
        }
        if (mDone || mUnit->HasState(UNITSTATE_NeedToTerminateTask)) return kTaskDone;
        if (!mNavigating) {
            nav->SetMoving(false);
            if (!nav->SetGoal(mGoal,false)) return kTaskDone;
            UpdateCommandSpeed(*mUnit);
            mNavigating=true;
            mDone=false;
            return 1;
        }
    }
    return 5;
}

void CUnitPatrolTask::OnEvent(EAiNavigatorEvent event) {
    if (mNavigating && (event==AINAVEVENT_Failed || event==AINAVEVENT_Aborted ||
                        event==AINAVEVENT_Succeeded)) {
        mDone=true;
        mNavigating=false;
    }
    Wake(0,false);
}

void CUnitPatrolTask::OnEvent(ECommandEvent) {
    mGoal=NavigationGoal(CommandGoalCell(*mCommand,*mUnit));
    if (mUnit->mNavigator && mNavigating) mUnit->mNavigator->SetGoal(mGoal,false);
    RebuildBox();
}

CUnitPatrolTask* CreatePatrolTask(CCommandTask& parent,const NavigationGoal& goal,bool aggressive) {
    return new CUnitPatrolTask(parent,goal,aggressive);
}

CUnitPatrolTask* CreateFormPatrolTask(CCommandTask& parent,const NavigationGoal& goal) {
    return new CUnitPatrolTask(parent,goal,false);
}

CCommandTask* CommandTaskFactory::Patrol(CCommandTask& parent,const NavigationGoal& goal,bool aggressive) {
    return CreatePatrolTask(parent,goal,aggressive);
}
CCommandTask* CommandTaskFactory::FormPatrol(CCommandTask& parent,const NavigationGoal& goal) {
    return CreateFormPatrolTask(parent,goal);
}
} // namespace Moho

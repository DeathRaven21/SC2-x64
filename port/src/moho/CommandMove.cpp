#include "CommandMove.h"
#include "AiAttacker.h"
#include "AiNavigator.h"
#include "CommandNavigation.h"
#include "CommandQueue.h"
#include "CommandTaskActions.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "../gpg/FloatMath.h"
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
using NavListener=Listener<EAiNavigatorEvent>;
using CommandListener=Listener<ECommandEvent>;

Vector2f LoadPoint(const Vector2f& p) {
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y)};
}

void ClearTargetAndUpdateSpeed(Unit& unit) {
    if (unit.HasState(UNITSTATE_Immobile) &&
        unit.GetUnitBlueprint()->mAI.mAttacker.mNeedUnpack && unit.mAttacker)
        unit.mAttacker->ClearTarget();
    UpdateCommandSpeed(unit);
}

float DistanceSquared(Vector2f a,Vector2f b) {
    float x=a.x-b.x,z=a.y-b.y;
    return x*x+z*z;
}

void StartMoving(Unit& unit) {
    unit.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Moving;
}

void StopMoving(Unit& unit) {
    unit.mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_Moving);
}
} // namespace

bool AbortAfterMove(EUnitCommandType type) {
    switch (type) {
    case UNITCOMMAND_None:
    case UNITCOMMAND_Stop:
    case UNITCOMMAND_Dive:
    case UNITCOMMAND_BuildMobile:
    case UNITCOMMAND_Nuke:
    case UNITCOMMAND_EMP:
    case UNITCOMMAND_Teleport:
    case UNITCOMMAND_Reclaim:
    case UNITCOMMAND_Capture:
    case UNITCOMMAND_DetachFromTransport:
    case UNITCOMMAND_Upgrade:
    case UNITCOMMAND_KillSelf:
    case UNITCOMMAND_DestroySelf:
    case UNITCOMMAND_Ability:
        return true;
    default:
        return false;
    }
}

CUnitMoveTask::CUnitMoveTask(CCommandTask& parent,const Vector2f& goal,bool transport,
                             CUnitCommand* command,bool fixed,float radius)      // 0x6ea3b0
    : CCommandTask(parent),mParent(&parent),mGoal(LoadPoint(goal)),mCommand(command),
      mTransport(transport),mFixed(fixed),mRadiusSquared(radius*radius) {}

bool CUnitMoveTask::Begin() {
    auto* nav=mUnit->mNavigator;
    if (!nav || !nav->SetGoalXZ(mGoal,false)) return false;
    auto reached=nav->GoalPosition();
    // The original compares all eight bytes, including signed zeros.
    if (std::memcmp(&mGoal,&reached,8)!=0) {                                   // 0x6ec1e0
        if (mRadiusSquared>0) {
            float delta=float(draw::Sqrt(DistanceSquared(mGoal,reached)));
            double remaining=draw::Sqrt(mRadiusSquared)-delta;
            float radius=remaining>.01f ? float(remaining) : .01f;
            mRadiusSquared=radius*radius;
        }
        mGoal=reached;
    }
    nav->Subscribe(*this);
    nav->SetMoving(true);
    StartMoving(*mUnit);
    if (!mCommand.Get() && mUnit->mCommandQueue)
        mCommand.Set(mUnit->mCommandQueue->Front());
    if (auto* command=mCommand.Get()) command->Subscribe(*this);
    ClearTargetAndUpdateSpeed(*mUnit);
    return true;
}

CUnitMoveTask::~CUnitMoveTask() {
    if (mCommand.Get()) CommandListener::Unsubscribe();
    if (!mUnit) return; // blank archive object
    if (mTransport) mUnit->mUnit784.Set(nullptr);
    StopMoving(*mUnit);
    if (mUnit->mSim)
        SIM_Log(*mUnit->mSim,"  CUnitMoveTask::~CUnitMoveTask(), mUnit=0x%08x\n",mUnit->GetId().value);
    if (auto* queue=mUnit->mCommandQueue) {
        auto* next=queue->Second();
        mAbort=AbortAfterMove(queue->mType) || (next && AbortAfterMove(next->mVariable.mType));
    }
    if (auto* nav=mUnit->mNavigator) {
        NavListener::Unsubscribe();
        nav->SetMoving(false);
        if (mAbort) nav->AbortMove(false);
    }
    if (mReserved) ReleaseCommandArea(*mUnit);
}

int CUnitMoveTask::Execute() {
    if (mUnknown24==0) {
        if (!Begin()) return kTaskDone;
        ++mUnknown24;
    }
    if (mDone) return kTaskDone;
    if (mRadiusSquared<=0) {
        auto* target=mUnit->mUnit784.Get();
        if (mTransport && target && target->HasCategory("TRANSPORTATION")) {
            if (mUnit->mNavigator) NavListener::Unsubscribe();
            if (!target->IsDead() && target->mTransport)
                RequireCommandActions(mSim).CallTransport(*mParent,*target);
            mDone=true;
            return 1;
        }
        mDone=true;
        return kTaskWait;
    }
    if (mRadiusSquared>0) {
        auto& p=mUnit->GetPosition();
        if (!(mRadiusSquared>DistanceSquared(mGoal,{p.x,p.z}))) return 1;
    }
    return kTaskDone;
}

void CUnitMoveTask::OnEvent(EAiNavigatorEvent event) {
    switch (int(event)) {
    case AINAVEVENT_Failed:
    case AINAVEVENT_Aborted:
        if (mResultOut) *mResultOut=AIRESULT_Fail;
        mDone=true;
        break;
    case AINAVEVENT_Succeeded:
        if (mResultOut) *mResultOut=AIRESULT_Success;
        mDone=true;
        break;
    case 3:
        if (!mTransport) return;
        if (mResultOut) *mResultOut=AIRESULT_Success;
        mAbort=false;
        break;
    }
    if (mRadiusSquared<=0) Wake(0,false);
    else mDone=true;
}

void CUnitMoveTask::OnEvent(ECommandEvent) {
    auto* nav=mUnit->mNavigator;
    auto* command=mCommand.Get();
    if (mFixed || !nav || !command) return;
    auto cell=CommandGoalCell(*command,*mUnit);
    if (!mAdjust) {
        nav->SetGoal(NavigationGoal(cell),false);
        mGoal=LoadPoint(nav->GoalPosition());
        return;
    }
    auto point=mUnit->GetFootprint()->Center(*mUnit->mSim->mMap,cell);
    gpg::Rect2f bounds{};
    RequireCommandActions(mSim).AdjustDestination(*mUnit,point,bounds,mUnit->mArmy->Flag194(),false);
    nav->SetGoal(NavigationGoal(FootprintCell(*mUnit->GetFootprint(),point)),false);
    mGoal=LoadPoint(nav->GoalPosition());
    if (mReserved) {
        ReleaseCommandArea(*mUnit);
        ReserveCommandArea(*mUnit,mUnit->GetFootprint()->Bounds(SCoordsVec2{point.x,point.z}),false);
    }
}

CUnitFormAndMoveTask::CUnitFormAndMoveTask(CCommandTask& parent,const Vector2f& goal)
    : CCommandTask(parent),mGoal(LoadPoint(goal)) {}

CUnitFormAndMoveTask::~CUnitFormAndMoveTask() {
    if (!mUnit) return;
    StopMoving(*mUnit);
    if (mCommand) CommandListener::Unsubscribe();
    if (mUnit->mNavigator) NavListener::Unsubscribe();
}

bool CUnitFormAndMoveTask::Begin() {
    auto* nav=mUnit->mNavigator;
    if (!nav) return false;
    nav->Subscribe(*this);
    if (!nav->SetGoalXZ(mGoal,false)) return false;
    mGoal=LoadPoint(nav->GoalPosition());
    StartMoving(*mUnit);
    if (auto* queue=mUnit->mCommandQueue) {
        mCommand=queue->Front();
        if (mCommand) mCommand->Subscribe(*this);
    }
    ClearTargetAndUpdateSpeed(*mUnit);
    if (mThread) mThread->StartWaiting();
    return true;
}

int CUnitFormAndMoveTask::Execute() {
    if (!mUnknown24) {
        if (!Begin()) return kTaskDone;
        ++mUnknown24;
    }
    return mDone ? kTaskDone : 1;
}

void CUnitFormAndMoveTask::OnEvent(EAiNavigatorEvent event) {
    if (event==AINAVEVENT_Failed || event==AINAVEVENT_Aborted || event==AINAVEVENT_Succeeded) {
        mDone=true;
        if (mResultOut) *mResultOut=event==AINAVEVENT_Succeeded ? AIRESULT_Success : AIRESULT_Fail;
    }
    Wake(0,false);
}

void CUnitFormAndMoveTask::OnEvent(ECommandEvent event) {
    if (int(event)!=0 || !mCommand) return;
    auto point=mCommand->mTarget.Position(false);
    auto cell=TruncatedCell(point);
    auto* agent=mUnit->mNavigationAgent;
    if (!agent || (agent->mGoalCell.x==cell.x && agent->mGoalCell.z==cell.z)) return;
    if (auto* nav=mUnit->mNavigator) {
        nav->UpdateGoal(point);
        mGoal=LoadPoint(nav->GoalPosition());
    }
}

CUnitMoveTask* CreateMoveTask(CCommandTask& parent,const gpg::Vector3& p,bool transport) {
    return new CUnitMoveTask(parent,{p.x,p.z},transport,nullptr,false,0);
}
CUnitMoveTask* CreateMoveTask(CCommandTask& parent,const Vector2f& p,CUnitCommand* cmd,bool fixed) {
    return new CUnitMoveTask(parent,p,false,cmd,fixed,0);                       // 0x6eb090
}
CUnitMoveTask* CreateMoveTask(CCommandTask& parent,const NavigationGoal& goal,CUnitCommand* cmd,bool fixed) {
    return CreateMoveTask(parent,goal.PointFor(*parent.mUnit),cmd,fixed);      // 0x6eb0f0
}
CUnitMoveTask* CreateMoveWithinTask(CCommandTask& parent,const gpg::Vector3& p,float radius) {
    return new CUnitMoveTask(parent,{p.x,p.z},false,nullptr,false,radius);     // 0x6eb120
}
CUnitFormAndMoveTask* CreateFormMoveTask(CCommandTask& parent,const gpg::Vector3& p) {
    return new CUnitFormAndMoveTask(parent,{p.x,p.z});
}
CUnitFormAndMoveTask* CreateFormMoveTask(CCommandTask& parent,const Vector2f& p) {
    return new CUnitFormAndMoveTask(parent,p);
}
CUnitFormAndMoveTask* CreateFormMoveTask(CCommandTask& parent,const NavigationGoal& goal) {
    return new CUnitFormAndMoveTask(parent,goal.PointFor(*parent.mUnit));
}

void CommandTaskActions::MoveTo(CCommandTask& parent,const NavigationGoal& goal,
                                CUnitCommand* command,bool fixed) {
    if (!parent.mThread) throw std::logic_error("movement requires a parent task thread");
    CreateMoveTask(parent,goal,command,fixed);
}
} // namespace Moho

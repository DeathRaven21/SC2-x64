#include "CommandJump.h"
#include "AbilityBlueprint.h"
#include "AiNavigator.h"
#include "BoundsTree.h"
#include "CommandControl.h"
#include "CommandTaskFactory.h"
#include "EntityScript.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "UnitNavigation.h"
#include "UnitTerrain.h"
#include "../gpg/FloatMath.h"
#include <cmath>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
constexpr auto movementUnset=ERuleBPUnitMovementType(11);
constexpr auto jumping=(1LL<<UNITSTATE_Moving)|(1LL<<UNITSTATE_Jumping);

bool OverWater(ERuleBPUnitMovementType m) {
    return m==RULEUMT_AmphibiousFloating || m==RULEUMT_Hover;
}
Vec Copy(const Vec& v) {
    return {gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)};
}
float Distance(const Vec& a,const Vec& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return float(draw::Sqrt(z*z+x*x));
}
unsigned TruncTick(double n) {
    return n>=-0x1p63 && n<0x1p63 ? unsigned(std::int64_t(n)) : 0;
}
} // namespace

CUnitJumpTask::CUnitJumpTask(CCommandTask& parent,CUnitCommand& cmd,Vec dest)
    : CCommandTask(parent),mParent(&parent),mDestination(dest),mCommand(&cmd) {}

float CUnitJumpTask::GroundHeight() const {
    const auto& p=mDestination;
    const auto& map=*mSim->mMap;
    return OverWater(mMovement) ? map.SurfaceHeight(p.x,p.z) : float(map.TerrainHeight(p.x,p.z));
}

float CUnitJumpTask::Speed() const {
    return mUnit->GetAttributes().mValues[2]*mUnit->GetUnitBlueprint()->mPhysics.mMaxSpeed;
}

void CUnitJumpTask::Descend(float remaining,bool cancel) {
    auto& motion=*mUnit->mUnitMotion;
    float height=std::fabs(mUnit->GetTransform().position.y-GroundHeight());
    float speed=Speed();
    motion.mVerticalOffset=height;
    // Retain both divisions, including their zero-distance results.
    motion.mVerticalSpeed=cancel ? (height/(height/(speed*speed)))*2.f : height/(remaining/speed);
    auto cell=TruncatedCell(mDestination);
    motion.ChangeLayer(PathWater(*mSim,cell.x,cell.z)?LAYER_Water:LAYER_Land);
}

void CUnitJumpTask::Restore() {
    auto& data=mUnit->mUnitVariable;
    data.mUnknown20&=~jumping;
    auto& caps=mUnit->GetAttributes().mCommandCaps;
    caps=ERuleBPUnitCommandCaps(caps|mSavedCaps);
    for (const auto& ability:mAbilities) {
        auto* item=FindUnitAbility(*mUnit,ability.mAbilityId);
        if (item && !item->mEnabled && ability.mEnabled) item->SetEnabled(true);
    }
    data.mFlags68[5]=false;
    mUnit->mVariable.mUnknown116=true;
    ChangeMovement(*mUnit,mMovement);
    mUnit->mVariable.mUnknown117=false;
    data.mUnknown04[3]=mSim->mTick;
    ScopedWeakPtr<Unit> alive(mUnit);
    CallEntityMethod(*mUnit,"OnUnitJump",false);
    if (!alive.Get()) return;
    if (auto* agent=mUnit->mNavigationAgent) {
        agent->mFlagsA0&=~1u;
        if (auto* grid=AgentCosts(*agent)) {
            auto cell=ClampToPathGrid(*grid,agent->mCell);
            PathSearch(*grid).Adjust(cell,TruncatedCell(mPreviousPosition),254,20);
            Vec pos=agent->mPosition;
            if (cell.x!=agent->mCell.x || cell.z!=agent->mCell.z) {
                pos.x=float(cell.x);
                pos.z=float(cell.z);
            }
            agent->SetPosition(pos,false);
        }
        agent->mPositionFlags|=3;
    }
}

CUnitJumpTask::~CUnitJumpTask() {
    if (!mUnit) return;                                                       // empty archive record
    if (auto* nav=mUnit->mNavigator) {
        Unsubscribe();
        nav->AbortMove(false);
        nav->SetMoving(false);
    }
    if (mUnit->IsDead()) return;
    if (mAirborne && mUnit->mUnitMotion) {
        Descend(0,true);
        mAirborne=false;
    }
    if (mRestore) Restore();
}

bool CUnitJumpTask::Start() {
    auto* nav=mUnit->mNavigator;
    if (!nav || !mUnit->mNavigationAgent || !mUnit->mUnitMotion || !mCommand.Get()) return false;
    mAirborne=mRestore=true;
    ScopedWeakPtr<Unit> alive(mUnit);
    CallEntityMethod(*mUnit,"OnUnitJump",true);
    if (!alive.Get()) {
        mUnit=nullptr;
        return false;
    }

    auto& data=mUnit->mUnitVariable;
    data.mUnknown20|=jumping;
    if (auto* cmd=mCommand.Get()) cmd->mUnknown14B=false;
    auto& caps=mUnit->GetAttributes().mCommandCaps;
    mSavedCaps=caps;
    caps={};
    const auto n=data.mAbilities.size();                                      // 0x6b0200
    for (unsigned i=0;i<n;++i) {
        auto* item=FindUnitAbility(*mUnit,i);
        if (!item || !item->mBlueprint) continue;
        mAbilities.emplace_back(item->mBlueprint->mResourceId.mName,item->mEnabled);
        if (item->mEnabled) item->SetEnabled(false);
    }
    data.mFlags68[5]=true;
    mUnit->mVariable.mUnknown116=true;
    mDistance=Distance(mUnit->GetPosition(),mDestination);
    float ground=GroundHeight();
    float y=mUnit->GetTransform().position.y;
    float delta=std::fabs(ground-y);
    float height;
    if (mDistance<10.f) height=ground>y ? delta : 1.f;
    else if (delta<1.f) height=float(mDistance*.2);
    else height=ground>y ? delta+2.f : 3.f;
    auto& motion=*mUnit->mUnitMotion;
    motion.mJumpHeight=height;
    motion.mVerticalSpeed=height/(mDistance/Speed())*2.f;
    motion.ChangeLayer(LAYER_Air);
    ChangeMovement(*mUnit,RULEUMT_Jump);
    mUnit->mVariable.mUnknown117=true;
    mUnit->mNavigationAgent->mFlagsA0|=1;
    ChangeUnitLayer(*mUnit,LAYER_Air);
    nav->Subscribe(*this);
    nav->SetMoving(true);
    nav->SetGoalXYZ(mDestination,false);
    return true;
}

int CUnitJumpTask::Execute() {
    if (mMovement==movementUnset) mMovement=mUnit->mUnitVariable.mMovement;
    switch (mUnknown24) {
    case 0: {
        mPreviousPosition=Copy(mUnit->GetPosition());
        auto cell=TruncatedCell(mDestination);
        if (!AdjustPathCell(*mSim,mUnit->mUnitVariable.mPathMove,cell,254,20)) return kTaskDone;
        mDestination.x=float(cell.x);
        mDestination.z=float(cell.z);
        if (PathWater(*mSim,cell.x,cell.z) && !OverWater(mMovement)) return kTaskDone;
        mDistance=Distance(mUnit->GetPosition(),mDestination);
        float bonus=0;
        if (auto* agent=mUnit->mNavigationAgent)
            if (auto group=agent->mGroup.lock()) bonus=group->mUnknown58*2.f;
        if (mDistance>=bonus+mUnit->GetAttributes().mValues[27]) return kTaskDone;
        ++mUnknown24;
        return 0;
    }
    case 1: {
        float last=float(mUnit->mUnitVariable.mUnknown04[3]);
        if (last>0.f) {
            double ready=last+double(mUnit->GetUnitBlueprint()->mGeneral.mJumpCooldown)*10;
            unsigned now=unsigned(mSim->mTick);
            if (TruncTick(ready)>now) {
                if (auto* nav=mUnit->mNavigator) {
                    nav->AbortMove(false);
                    ready=float(ready);                                       // reload after callback
                }
                return int(TruncTick(ready-now+1));
            }
        }
        ++mUnknown24;
        return 0;
    }
    case 2:
        if (!Start()) return kTaskDone;
        ++mUnknown24;
        return 1;
    case 3:
        if (mAirborne) {
            const auto& pos=mUnit->GetPosition();
            float remaining=Distance(pos,mDestination);
            if (!draw::CompareVectorBytes(mPreviousPosition,pos)) ++mStillTicks;
            mPreviousPosition=Copy(pos);
            // Counts equal samples across the whole flight.
            if (float(mDistance*.33)>remaining || mStillTicks>=50) {
                Descend(remaining,false);
                ++mUnknown24;
            }
        }
        return 1;
    case 4:
        if (mUnit->mVariable.mLayer!=LAYER_Air) {
            mAirborne=false;
            mUnknown24=5;
        }
        return 1;
    case 5:
        if (mUnit->mNavigator && !mUnit->mNavigator->IsIdle()) return 1;
        return kTaskDone;
    default: return kTaskDone;
    }
}

void CUnitJumpTask::OnEvent(EAiNavigatorEvent event) {
    if (event==3) return;
    if (event==AINAVEVENT_Failed || event==AINAVEVENT_Aborted) *mResultOut=AIRESULT_Fail;
    else if (event==AINAVEVENT_Succeeded) *mResultOut=AIRESULT_Success;
    Wake(0,false);
}

CCommandTask* CommandTaskFactory::Jump(CCommandTask& parent,CUnitCommand& command,Vec destination) {
    return new CUnitJumpTask(parent,command,destination);
}
} // namespace Moho

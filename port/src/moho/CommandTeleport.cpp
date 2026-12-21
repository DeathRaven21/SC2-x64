#include "CommandTeleport.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "EntityScript.h"
#include "LuaCallObserver.h"
#include "LuaVectors.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include <cstdint>
#include <limits>

namespace Moho {
namespace {
constexpr auto teleporting=1LL<<UNITSTATE_Teleporting;

// 0x6fa290, 0x6fa5e0. The destination uses the adjusted path cell, with
// height zero. The original quaternion is carried through unchanged.
void TeleportUnit(Unit& passenger,Unit& source,SOCellPos cell,draw::Rotation rotation) {
    auto* L=passenger.mSim->mLua;
    auto orient=SCR_VectorObject(L,rotation);
    auto point=SCR_VectorObject(L,gpg::Vector3{float(cell.x),0,float(cell.z)});
    auto teleporter=source.GetLuaObject();
    ScopedWeakPtr<CScriptObject> alive(&passenger);
    auto callback=passenger.Get("OnTeleportUnit");
    L=callback.State();
    if (!L || !alive.Get()) return;
    const int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && passenger.Table().Push()) {
        for (auto* arg:{&teleporter,&point,&orient})
            if (!arg->PushArgument(L).State()) lua_pushnil(L);
        LuaCallback(L,4,0,"OnTeleportUnit");
    }
    lua_settop(L,top);
}
} // namespace

int TeleportDuration(const Unit& unit) {
    float ticks=unit.GetUnitBlueprint()->mTransport.mTeleportTime*10.f;
    return ticks>=-0x1p31f && ticks<0x1p31f ? int(ticks):std::numeric_limits<int>::min();
}

bool TeleportCoolingDown(const Unit& unit,unsigned now,int& delay) {
    // 0x6cc01b and 0x6f98d5 convert the previous tick as unsigned, round
    // to float, then truncate the sum to a 64-bit integer and use its low word.
    float last=float(unsigned(unit.mUnitVariable.mUnknown04[4]));
    if (last==0) return false;
    long double end=last+unit.GetUnitBlueprint()->mGeneral.mTeleportCooldown*10.L;
    unsigned ready=end>=-0x1p63L && end<0x1p63L ? unsigned(std::int64_t(end)):0;
    if (ready<=now) return false;
    delay=int(ready-now+1);
    return true;
}

CUnitTeleportTask::CUnitTeleportTask(CCommandTask& parent,const SCommandTarget& target,
                                     Unit& source,const VTransform& pose,bool checkRange)
    : CCommandTask(parent),mTarget(target),mTeleporter(&source),
      mCommand(mUnit->mCommandQueue->Front()),mRotation(draw::Rotation::Load(pose.rotation)),
      mCheckRange(checkRange),mSelf(mUnit==&source),mDuration(TeleportDuration(*mUnit)) {
    if (!mSelf) mUnknown24=3;
}

CUnitTeleportTask::~CUnitTeleportTask() {
    if (!mUnit) return;
    auto& data=mUnit->mUnitVariable;
    data.mUnknown20&=~teleporting;
    data.mUnknown2C[3]=0;
    if (auto* agent=mUnit->mNavigationAgent) {
        agent->SetPosition(agent->mPosition,false);
        if (auto group=agent->mGroup.lock();group && mUnknown24==4 && (mCell.x!=-1 || mCell.z!=-1))
            group->UpdateLeader({float(mCell.x),0,float(mCell.z)});
    }
    if (mUnknown24==4) {
        if (mResultOut) *mResultOut=AIRESULT_Success;
        if (auto* motion=mUnit->mUnitMotion) motion->SetDestination(mTarget.Position(false),{},LAYER_None);
        data.mUnknown04[4]=mSim->mTick;
    } else {
        if (mResultOut) *mResultOut=AIRESULT_Fail;
        CallEntityMethod(*mUnit,"OnFailedTeleport");
    }
    if (auto* motion=mUnit->mUnitMotion) motion->mUnknown90=true;
}

int CUnitTeleportTask::Execute() {
    switch (mUnknown24) {
    case 0: {
        auto& agent=*mUnit->mNavigationAgent;
        auto group=agent.mGroup.lock();
        if (group) group->mFlags&=~1u;
        float range=mUnit->GetAttributes().mValues[28];
        auto delta=mUnit->GetPosition()-mTarget.Position(false);
        float distance=float(draw::Sqrt(delta.x*delta.x+delta.z*delta.z));
        if (group) range+=group->mUnknown58*2.f;
        if (mCheckRange && distance>=range) return kTaskDone;
        // The second comparison survives the rejection above for unordered
        // operands. Keep the original branches and movement state test.
        if (mCheckRange && !(0.f>range) && !(range>=distance)) {
            if (agent.mUnknown28>1 && agent.mUnknown28!=4)
                CreateMoveWithinTask(*this,mTarget.Position(false),mUnit->GetAttributes().mValues[28]-1.f);
            return 1;
        }
        if (mUnit->mNavigator) mUnit->mNavigator->AbortMove(true);
        mUnknown24=1;
        return 1;
    }
    case 1: {
        int delay;
        if (mSelf && TeleportCoolingDown(*mUnit,mSim->mTick,delay)) return delay;
        ++mUnknown24;
        mUnit->mUnitVariable.mUnknown20|=teleporting;
        return kTaskAgain;
    }
    case 2:
        if (mDuration>mElapsed) {
            mUnit->mUnitVariable.mUnknown2C[3]=float(mElapsed)/float(mDuration);
            ++mElapsed;
            return 1;
        }
        mUnit->mUnitVariable.mUnknown2C[3]=0;
        mUnknown24=3;
        return kTaskAgain;
    case 3: {
        auto cell=TruncatedCell(mTarget.Position(false));
        if (!AdjustPathCell(*mSim,mUnit->mUnitVariable.mPathMove,cell,254,20)) return kTaskDone;
        mCommand->mUnknown14B=false;
        auto* source=mTeleporter.Get();
        if (!source || source->IsDead()) return kTaskDone;
        TeleportUnit(*mUnit,*source,cell,mRotation);
        ++mUnknown24;
        mCell=cell;
        return 1;
    }
    case 4: {
        auto* source=mTeleporter.Get();
        if (!source || source->IsDead() || source->IsDestroyed()) return kTaskDone;
        if (source!=mUnit && source->mTransport && !source->mTransport->BeaconIdle()) return kTaskDone;
        return mUnit && mUnit->HasState(UNITSTATE_Immobile) ? 1:kTaskDone;
    }
    default:
        return kTaskDone;
    }
}

CUnitTeleportTask* CreateTeleportTask(CCommandTask& parent,const SCommandTarget& target,
                                      Unit& source,const VTransform& pose,bool checkRange) {
    return new CUnitTeleportTask(parent,target,source,pose,checkRange);
}
CCommandTask* CommandTaskFactory::Teleport(CCommandTask& parent,const SCommandTarget& target,
                                           Unit& source,const VTransform& pose,bool checkRange) {
    return CreateTeleportTask(parent,target,source,pose,checkRange);
}
} // namespace Moho

#include "CommandCallTeleport.h"
#include "AiTransport.h"
#include "BoundsTree.h"
#include "CommandDestination.h"
#include "CommandMove.h"
#include "CommandPath.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "CommandTeleport.h"
#include "EntityScript.h"
#include "LuaCallObserver.h"
#include "LuaVectors.h"
#include "NavigationGoal.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"

namespace Moho {
namespace {
constexpr auto loading=1LL<<UNITSTATE_TransportLoading;
constexpr auto waiting=1LL<<UNITSTATE_WaitingForTransport;

void AssignSpot(Unit& carrier,Unit& passenger,const LuaObject& destination) {  // 0x6cd8c0, 0x6cde10
    ScopedWeakPtr<CScriptObject> alive(&carrier);
    auto callback=carrier.Get("OnAssignTeleportSpot");
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    const int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && carrier.Table().Push()) {
        if (!passenger.Table().PushArgument(L).State()) lua_pushnil(L);
        if (!destination.PushArgument(L).State()) lua_pushnil(L);
        LuaCallback(L,3,0,"OnAssignTeleportSpot");
    }
    lua_settop(L,top);
}
} // namespace

CUnitCallTeleport::CUnitCallTeleport(CCommandTask& parent,Unit& carrier)
    : CCommandTask(parent),mCarrier(&carrier) {
    mUnit->mUnitVariable.mUnknown20|=loading;
    if (!carrier.HasUnitMotion()) mUnknown24=1;
    mDuration=TeleportDuration(*mUnit);
}

CUnitCallTeleport::~CUnitCallTeleport() {
    if (!mUnit) return;
    mUnit->mUnitVariable.mUnknown20&=~(loading|waiting);
    mUnit->mUnitVariable.mUnknown2C[3]=0;
    if (mReserved) {
        ReleaseCommandArea(*mUnit);
        mReserved=false;
    }
    if (auto* u=mCarrier.Get();u && u->mTransport && !u->IsDead())
        u->mTransport->RemoveWaiting(mUnit);
    if (!mReleased)
        if (auto* u=mCarrier.Get();u && u->mTransport && !u->IsDead())
            u->mTransport->RemovePending(mUnit,true);
    if (mResultOut) *mResultOut=mReleased ? AIRESULT_Success:AIRESULT_Fail;
}

int CUnitCallTeleport::Execute() {
    auto* carrier=mCarrier.Get();
    if (mUnit->IsDead() || !carrier || carrier->IsDead() ||
        (carrier->HasUnitMotion() && mUnknown24 && !carrier->HasState(UNITSTATE_TransportLoading)) ||
        !draw::CompareVectorBytes(carrier->mTransport->BeaconPosition(),{})) {
        if (mUnknown24==3) mReleased=true;
        return kTaskDone;
    }
    carrier->mTransport->HasPending(mUnit);                                    // return value discarded
    switch (mUnknown24) {
    case 0: {
        auto path=mUnit->mUnitVariable.mPathMove;
        if (path==PMT_Invalid || !PathConnected(*mSim,path,TruncatedCell(mUnit->GetPosition()),
                                               TruncatedCell(carrier->GetPosition()))) return kTaskDone;
        if (!carrier->HasState(UNITSTATE_TransportLoading) ||
            mUnit->mCommandQueue->Front()!=carrier->mCommandQueue->Front()) return 10;
        ++mUnknown24;
        return 3;
    }
    case 1: {
        mUnit->mUnitVariable.mUnknown20|=waiting;
        float range=carrier->GetUnitBlueprint()->mTransport.mStorageRange;
        range=(range<=0 ? 4.f:range)+1.f;
        auto delta=mUnit->GetPosition()-carrier->GetPosition();
        if (delta.z*delta.z+delta.x*delta.x>range*range) {
            draw::Normalize(delta);
            auto point=carrier->GetPosition()+delta*range;
            AssignSpot(*carrier,*mUnit,SCR_VectorObject(mSim->mLua,point));
            CreateMoveWithinTask(*this,mCarrier.Get()->GetPosition(),range);
        }
        ++mUnknown24;
        return kTaskAgain;
    }
    case 2: {
        int delay;
        if (TeleportCoolingDown(*mUnit,mSim->mTick,delay)) return delay;
        if (mDuration>mElapsed) {
            mUnit->mUnitVariable.mUnknown2C[3]=float(mElapsed)/float(mDuration);
            ++mElapsed;
            return 1;
        }
        mUnit->mUnitVariable.mUnknown2C[3]=0;
        ++mUnknown24;
        return kTaskAgain;
    }
    case 3: {
        if (!carrier->mTransport->BeaconIdle()) return 10;
        mCarrier.Get()->mTransport->RemovePending(mUnit,true);
        auto dest=mCarrier.Get()->mTransport->BeaconPosition();
        AdjustCommandDestination(*mUnit,dest,{},mUnit->mArmy->Flag194(),0);
        auto area=mUnit->GetFootprint()->Bounds(SCoordsVec2{dest.x,dest.z});
        ReserveCommandArea(*mUnit,area,false);
        CallEntityMethod(*mCarrier.Get(),"OnTeleporterReleaseUnit",mUnit);
        mReserved=true;
        CreateTeleportTask(*this,SCommandTarget(dest),*mCarrier.Get(),mUnit->GetTransform(),false);
        ++mUnknown24;
        mReleased=true;
        return 1;
    }
    case 4:
        return kTaskDone;
    default:
        return 1;
    }
}

CUnitCallTeleport* CreateCallTeleport(CCommandTask& parent,Unit* carrier) {
    if (!carrier || carrier->IsDead() || !carrier->HasCategory("TELEPORTATION")) return nullptr;
    return new CUnitCallTeleport(parent,*carrier);
}
CCommandTask* CommandTaskFactory::CallTeleport(CCommandTask& parent,Unit& carrier) {
    return CreateCallTeleport(parent,&carrier);
}
} // namespace Moho

#include "CommandCallTransport.h"
#include "AiTransport.h"
#include "CommandMove.h"
#include "CommandPath.h"
#include "CommandQueue.h"
#include "CommandTaskActions.h"
#include "CommandTaskFactory.h"
#include "EntityScript.h"
#include "NavigationGoal.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"

namespace Moho {
namespace {
constexpr auto loading=1LL<<UNITSTATE_TransportLoading;
constexpr auto waiting=1LL<<UNITSTATE_WaitingForTransport;

float DistanceSq(Unit& a,Unit& b) {
    auto p=a.GetPosition()-b.GetPosition();
    return p.x*p.x+p.z*p.z;
}
float Range(Unit& carrier) {
    float range=carrier.GetUnitBlueprint()->mTransport.mStorageRange;
    return range<=0?4.f:range;
}
CUnitCommand* Current(Unit& u) {
    return u.mCommandQueue?u.mCommandQueue->Front():nullptr;
}
} // namespace

CUnitCallTransport::CUnitCallTransport(CCommandTask& parent,Unit& carrier)
    : CCommandTask(parent),mCarrier(&carrier),mTime(10.f),mStart(VTransform::Load(carrier.GetTransform())),
      mEnd(VTransform::Load(carrier.GetTransform())) {
    mUnit->mUnitVariable.mUnknown20|=loading;
    if (mUnit->HasState(UNITSTATE_WaitForFerry)) mUnknown24=1;
}

CUnitCallTransport::~CUnitCallTransport() {
    if (mUnit) {
        auto& state=mUnit->mUnitVariable.mUnknown20;
        state&=~(loading|waiting);
        if (!mBoarded) {
            if (mUnit->HasState(UNITSTATE_Teleporting)) {
                CallEntityMethod(*mUnit,"OnStopTransportBeamUp");
                state&=~(1LL<<UNITSTATE_Teleporting);
            }
            if (mUnit->mUnitMotion && mTime<10.f) mUnit->mUnitMotion->Detach(*mUnit,false,false);
            if (auto* u=mCarrier.Get();u && u->mTransport && !u->IsDead()) {
                u->mTransport->CancelPickup(*mUnit);
                if (auto* live=mCarrier.Get();live && live->mTransport)
                    live->mTransport->RemovePending(mUnit,true);
            }
        }
    }
    if (mResultOut) *mResultOut=mBoarded?AIRESULT_Success:AIRESULT_Fail;
}

int CUnitCallTransport::Execute() {
    auto* carrier=mCarrier.Get();
    if (!mUnit || mUnit->IsDead() || !mUnit->mUnitMotion || !carrier || carrier->IsDead())
        return kTaskDone;
    if (mUnknown24 && !carrier->HasState(UNITSTATE_TransportLoading)) return kTaskDone;
    auto* transport=carrier->mTransport;
    switch (mUnknown24) {
    case 0:
        if (mUnit->mUnitVariable.mPathMove==PMT_Invalid ||
            !PathConnected(*mSim,mUnit->mUnitVariable.mPathMove,
                           TruncatedCell(mUnit->GetPosition()),TruncatedCell(carrier->GetPosition())))
            return kTaskDone;
        if (!carrier->HasState(UNITSTATE_TransportLoading) ||
            carrier->HasState(UNITSTATE_HoldingPattern)) return 10;
        if (Current(*carrier)!=Current(*mUnit) && !carrier->HasState(UNITSTATE_AssistMoving))
            return 10;
        ++mUnknown24;
        return 3;
    case 1: {
        float range=Range(*carrier);
        if (range*range>=DistanceSq(*mUnit,*carrier)) {
            ++mUnknown24;
            return kTaskAgain;
        }
        if (!transport || !transport->HasPending(mUnit)) return kTaskDone;
        mUnit->mUnitVariable.mUnknown20|=waiting;
        if (!mThread) throw std::logic_error("transport movement requires a task thread");
        CreateMoveWithinTask(*this,carrier->GetPosition(),range);
        ++mUnknown24;
        return 1;
    }
    case 2: {
        if (!transport || !transport->HasPending(mUnit)) return kTaskDone;
        if (!transport->ActivePending(mUnit)) return 10;
        float range=Range(*carrier)+1.f;
        if (DistanceSq(*mUnit,*carrier)>range*range) {
            if (++mRetries>5) return kTaskDone;
            --mUnknown24;
            return kTaskAgain;
        }
        transport->AddToStorage(*mUnit);
        mBoarded=true;
        return kTaskDone;
    }
    default: return 1;
    }
}

CUnitCallTransport* CreateCallTransport(CCommandTask& parent,Unit* carrier) {
    if (!carrier || carrier->IsDead() || !carrier->mTransport) return nullptr;
    return new CUnitCallTransport(parent,*carrier);
}

CCommandTask* CommandTaskFactory::CallTransport(CCommandTask& parent,Unit& carrier) {
    return CreateCallTransport(parent,&carrier);
}
void CommandTaskActions::CallTransport(CCommandTask& parent,Unit& carrier) {
    if (!parent.mThread) throw std::logic_error("transport pickup requires a parent task thread");
    CreateCallTransport(parent,&carrier);
}
} // namespace Moho

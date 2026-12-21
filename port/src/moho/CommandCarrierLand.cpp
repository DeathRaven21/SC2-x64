#include "CommandCarrierLand.h"
#include "AiTransport.h"
#include "CAiBrain.h"
#include "CommandMove.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "EntityScript.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "UnitNavigation.h"
#include "UnitTerrain.h"
#include <limits>

namespace Moho {
namespace {
constexpr auto loading=1LL<<UNITSTATE_TransportLoading;
constexpr auto noHeight=std::numeric_limits<float>::infinity();
} // namespace

CUnitCarrierLand::CUnitCarrierLand(CCommandTask& parent,Unit& carrier)
    : CCommandTask(parent),mCarrier(&carrier) {
    mUnit->mUnitVariable.mUnknown20|=loading;
    mUnit->SetBuildTarget(&carrier);
}

CUnitCarrierLand::~CUnitCarrierLand() {
    if (mUnit) {
        auto* motion=mUnit->mUnitMotion;
        if (motion) motion->mCarrierApproach=0;
        mUnit->mUnitVariable.mUnknown20&=~loading;
        mUnit->SetBuildTarget(nullptr);
        if (!mBoarded) {
            if (motion) {
                motion->mUnknown5C=noHeight;
                motion->ChangeLayer(LAYER_Air);
            }
            RefreshNavigationLayer(*mUnit);
            if (auto* carrier=mCarrier.Get();carrier && !carrier->IsDead() && carrier->mTransport)
                carrier->mTransport->CancelPickup(*mUnit);
        }
    }
    if (mResultOut) *mResultOut=mBoarded ? AIRESULT_Success:AIRESULT_Fail;
}

int CUnitCarrierLand::Execute() {
    auto* carrier=mCarrier.Get();
    if (!mUnit || mUnit->IsDead() || !mUnit->mUnitMotion || !carrier || carrier->IsDead() ||
        !carrier->mTransport) return kTaskDone;
    if (mUnit->HasState(UNITSTATE_Refueling)) {
        if (!carrier->IsIdle() || carrier->HasState(UNITSTATE_MovingUp) ||
            carrier->HasState(UNITSTATE_MovingDown)) return kTaskDone;
    } else if (mUnknown24>=1 && !carrier->HasState(UNITSTATE_TransportLoading)) return kTaskDone;
    auto& motion=*mUnit->mUnitMotion;
    auto& transport=*carrier->mTransport;
    switch (mUnknown24) {
    case 0:
        if (!transport.CanStore(*mUnit->GetUnitBlueprint())) {
            if (auto* army=mUnit->mArmy)
                if (auto* brain=army->GetBrain()) CallEntityMethod(*brain,"OnTransportFull");
            return kTaskDone;
        }
        mDelay=transport.ReservePickup(*mUnit,mPoint,mDirection,mHeight);
        mDirection.y=0;
        draw::Normalize(mDirection);
        // Delay increases the approach distance. It never sleeps the task.
        mApproach=mPoint-mDirection*(float(mDelay)+(mUnit->mUnknown9AF?20.f:2.f));
        ++mUnknown24;
        return 1;
    case 1:
        CreateMoveWithinTask(*this,mApproach,5.f);
        motion.SetHeading(mDirection);
        motion.mCarrierApproach=1;
        motion.mUnknown5C=mPoint.y;
        ++mUnknown24;
        return 1;
    case 2:
        if (carrier->mVariable.mLayer==LAYER_Sub || carrier->mVariable.mLayer==LAYER_Seabed)
            return 5;
        ++mUnknown24;
        return 1;
    case 3:
        CreateMoveWithinTask(*this,mPoint,2.f);
        motion.mUnknown5C=mPoint.y;
        motion.mCarrierApproach=2;
        UnregisterUnitNavigation(*mUnit);
        ++mUnknown24;
        return 1;
    case 4:
        motion.mUnknown5C=noHeight;
        transport.AddToStorage(*mUnit);
        mBoarded=true;
        return kTaskDone;
    default: return 1;
    }
}

CUnitCarrierLand* CreateCarrierLand(CCommandTask& parent,Unit* carrier) {
    if (!carrier || carrier->IsDead() || !carrier->mTransport) return nullptr;
    return new CUnitCarrierLand(parent,*carrier);
}
CCommandTask* CommandTaskFactory::CarrierLand(CCommandTask& parent,Unit& carrier) {
    return CreateCarrierLand(parent,&carrier);
}
} // namespace Moho

#include "CommandCarrierRetrieve.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "EntityDB.h"
#include "EntityScript.h"
#include "Unit.h"
#include "UnitMotion.h"

namespace Moho {
namespace {
constexpr auto loading=1LL<<UNITSTATE_TransportLoading;
CUnitCommand* Front(const Unit& unit) {
    return unit.mCommandQueue ? unit.mCommandQueue->Front():nullptr;
}
} // namespace

CUnitCarrierRetrieve::CUnitCarrierRetrieve(CCommandTask& parent,const UnitSet& passengers)
    : CCommandTask(parent),mRemaining(passengers) {
    CallEntityMethod(*mUnit,"OnStartTransportLoading");
    mUnit->mUnitVariable.mUnknown20|=loading;
    if (auto* db=mUnit->mSim->mEntities) mRemaining.MoveToTailOf(&db->mEntitySets);
}

CUnitCarrierRetrieve::~CUnitCarrierRetrieve() {
    if (mUnit) {
        CallEntityMethod(*mUnit,"OnStopTransportLoading");
        if (mUnit->mTransport) mUnit->mTransport->ResetPickup();
        mUnit->mUnitVariable.mUnknown20&=~loading;
    }
    if (!mComplete) {
        for (auto* entry:mRemaining.mMembers) {
            auto* passenger=entry ? entry->AsUnit():nullptr;
            if (passenger && !passenger->IsDead() && passenger->mNavigator)
                passenger->mNavigator->AbortMove(true);
        }
    }
    if (mResultOut) *mResultOut=mComplete ? AIRESULT_Success:AIRESULT_Fail;
}

int CUnitCarrierRetrieve::Execute() {
    if (!mUnit || mUnit->IsDead() ||
        (mUnknown24>=2 && mUnit->HasState(UNITSTATE_MovingDown))) return kTaskDone;
    switch (mUnknown24) {
    case 0: {
        auto* command=Front(*mUnit);
        for (auto* entry:mRemaining.mMembers) {
            auto* passenger=entry ? entry->AsUnit():nullptr;
            if (passenger && !passenger->IsDead() && !passenger->IsBeingBuilt() &&
                !passenger->HasState(UNITSTATE_Attached) && !passenger->IsDestroyed() &&
                Front(*passenger)!=command) return 1;
        }
        if (mUnit->mUnitVariable.mMovement==RULEUMT_SurfacingSub &&
            mUnit->mVariable.mLayer==LAYER_Sub) {
            mUnit->mUnitMotion->ChangeLayer(LAYER_Water);
            mUnknown24=1;
        } else {
            if (mUnit->mNavigator) mUnit->mNavigator->AbortMove(true);
            mUnknown24=2;
        }
        return 1;
    }
    case 1:
        if (mUnit->mVariable.mLayer==LAYER_Water || mUnit->mVariable.mLayer==LAYER_Air) {
            mUnit->mTransport->ResetPickup();
            ++mUnknown24;
        }
        return 1;
    case 2: {
        // The passenger's own landing task owns the approach. A passenger
        // that abandons the pickup also stops holding the carrier here.
        UnitSet finished;
        for (auto* entry:mRemaining.mMembers) {
            auto* passenger=entry ? entry->AsUnit():nullptr;
            if (passenger && (passenger->IsDead() || !passenger->HasState(UNITSTATE_TransportLoading) ||
                passenger->mBuildTarget.Get()!=mUnit || passenger==mUnit))
                finished.Insert(passenger);
        }
        for (auto* entry:finished.mMembers) mRemaining.Erase(entry->AsUnit());
        if (!mRemaining.mMembers.empty()) return 10;
        mComplete=true;
        return kTaskDone;
    }
    default: return 1;
    }
}

CCommandTask* CommandTaskFactory::CarrierRetrieve(CCommandTask& parent,const CommandUnits& units) {
    return new CUnitCarrierRetrieve(parent,units);
}
} // namespace Moho

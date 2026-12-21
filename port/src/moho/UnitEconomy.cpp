#include "UnitEconomy.h"
#include "EntityScript.h"
#include "SimArmy.h"
#include "SimulationTime.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <stdexcept>

namespace Moho {
namespace {
CEconomy& Economy(Unit& unit) {
    auto* economy=unit.mArmy ? unit.mArmy->GetEconomy() : nullptr;
    if (!economy) throw std::logic_error("unit has no army economy");
    return *economy;
}
void Add(SEconValue& total,const SEconValue& amount) {
    for (int i=0;i<3;++i) total[i]=amount[i]+total[i];
}
} // namespace

CEconRequest::CEconRequest(CEconomy& owner,SEconValue request) : mRequested(request) {
    MoveToTailOf(&owner.mRequests);
}

float CEconRequest::Fraction() const {
    float result=1;
    for (int i=0;i<3;++i) {
        if (mRequested[i]>0) {
            float fraction=mAvailable[i]/mRequested[i];
            // JA skips the assignment only for a strictly greater ratio.
            if (!(fraction>result)) result=fraction;
        }
    }
    return result;
}

SEconValue CEconRequest::Consume(float fraction) {
    return Consume({mRequested.mEnergy*fraction,mRequested.mMass*fraction,mRequested.mResearch*fraction});
}
SEconValue CEconRequest::Consume(SEconValue requested) {
    SEconValue amount;
    for (int i=0;i<3;++i) {
        float need=requested[i];
        amount[i]=mAvailable[i]>need ? need : mAvailable[i];
        float left=mAvailable[i]-amount[i];
        mAvailable[i]=left>0 ? left : 0.f;
    }
    return amount;
}

void SetUnitConsumption(Unit& unit,bool active) {
    auto& state=unit.mEconomy;
    auto& values=unit.GetAttributes().mValues;
    SEconValue requested{values[9]*SecondsPerTick,values[10]*SecondsPerTick,0};
    bool changed=state.mConsumptionActive!=active;
    state.mConsumptionActive=active;
    if (!state.mRequest) state.mRequest=std::make_unique<CEconRequest>(Economy(unit),requested);
    if (!active) {
        // Disabling also returns the existing allocation on a repeated call.
        // The original clears the request but leaves its available value intact.
        Add(Economy(unit).mGiven,state.mRequest->mAvailable);
        requested={};
    }
    state.mRequest->mRequested=requested;
    unit.mUnitVariable.mEconomy[2]=requested;
    if (changed) CallEntityMethod(unit,active ? "OnConsumptionActive" : "OnConsumptionInActive");
}

void SetUnitProduction(Unit& unit,bool active) {
    unit.mEconomy.mProductionActive=active;
    CallEntityMethod(unit,active ? "OnProductionActive" : "OnProductionInActive");
}

void UpdateUnitEconomy(Unit& unit) {
    auto& state=unit.mEconomy;
    auto* request=state.mRequest.get();
    auto& totals=unit.mUnitVariable.mEconomy;
    state.mConsumptionFraction=0;
    auto* bp=unit.GetUnitBlueprint();
    float rate=1;
    if (request && bp && !bp->mEconomy.mNaturalProducer) rate=request->Fraction();
    if (!unit.IsDead() && state.mConsumptionActive && request) {
        state.mConsumptionFraction=request->Fraction();
        Add(totals[1],request->Consume(state.mConsumptionFraction));
    }
    if (!bp || unit.IsBeingBuilt() || unit.IsDead() || !state.mProductionActive) {
        state.mStorage.reset();
        return;
    }

    SEconValue storage{bp->mEconomy.mStorageEnergy,bp->mEconomy.mStorageMass,0};
    if (storage.mEnergy==0 && storage.mMass==0) state.mStorage.reset();         // 0x7a2140
    else if (state.mStorage) state.mStorage->Set(storage);
    else state.mStorage=std::make_unique<CEconStorage>(Economy(unit),storage);

    // Apply the supply ratio before the tick interval. Reversing the order
    // changes the rounding of the production totals.
    auto& values=unit.GetAttributes().mValues;
    SEconValue produced;
    for (int i=0;i<3;++i) produced[i]=(values[11+i]*rate)*SecondsPerTick;
    auto& economy=Economy(unit);
    Add(economy.mGiven,produced);
    Add(economy.mRecorded,produced);
    Add(totals[0],produced);
}
} // namespace Moho

#pragma once
#include "simairrefuel_native.h"
#include "simretrieve_fixture.h"
#include "../src/moho/CommandCarrierLand.h"
#include "../src/moho/CommandCarrierRetrieve.h"

namespace retrieve {
struct RunFlight : FlightClient {
    using FlightClient::FlightClient;
    CUnitCarrierRetrieve* pickup=nullptr;
    void Pickup(Trip trip,U i) {
        PrepareFlight(Carrier,i);
        Install();
        p->mPickupDelay=int(i%4);
        if (trip!=Late) carrier.mCommands.emplace_back(&order);
        if (trip==Submarine) {
            drive.terrain.SetWater(true,1.25f);
            v.mVariable.mTransform28.position.y=.5f;
            v.mVariable.mTransform44=v.mPendingCoords=v.GetTransform();
            v.GetAttributes().mValues[1]=-.75f;
            v.mUnitMotion->mSurfaceOffset=-.75f;
            pad.mPhysics.mDiveSurfaceSpeed=2.5f;
            v.mVariable.mLayer=LAYER_Sub;
            v.mUnitVariable.mMovement=RULEUMT_SurfacingSub;
        }
        if (trip==SecondPassenger) {
            guest.mCommandQueue=&cargo;
            guest.mUnitVariable.mUnknown20=1LL<<UNITSTATE_TransportLoading;
            guest.mBuildTarget.Set(&v);
            order.mUnits.Insert(&guest);
        }
        auto start=[&](U j) {
            auto& parent=drive.command[j];
            parent.mUnit=j ? &v:&u;parent.mSim=&s;
            s.mTaskStage.NewThread(&parent,false);
            auto* child=Factory{}.CreateTask(&parent,*parent.mUnit,order);
            if (j) pickup=dynamic_cast<CUnitCarrierRetrieve*>(child);
            else Check(dynamic_cast<CUnitCarrierLand*>(child));
        };
        start(trip!=LeftFirst);start(trip==LeftFirst);
        Check(pickup && v.HasState(UNITSTATE_TransportLoading));
    }
    void Observe(Trip trip,U frame) {
        if (frame==8 && trip==Late) carrier.mCommands.emplace_back(&order);
        if (frame==5 && trip==Diving) v.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_MovingDown;
        if (trip==SecondPassenger && frame==290) {
            Check(drive.command[1].mThread && pickup->mRemaining.mMembers.size()==1);
            guest.mUnitVariable.mUnknown20=0;
            guest.mBuildTarget.Set(nullptr);
        }
        if (drive.command[1].mThread) {
            Show(pickup->mUnknown24);Show(U(pickup->mRemaining.mMembers.size()));
            Show(pickup->mComplete);
        }
        Show(p->mPickupDelay);Show(U(v.mVariable.mLayer));
        Show(u.mBuildTarget.Get()==&v);
        TraceFlight();
    }
    void FinishPickup(Trip trip) {
        Show(Loaded());Show(p->mPickupDelay);Show(p->mUsed);
        Check(!v.HasState(UNITSTATE_TransportLoading) && !u.HasState(UNITSTATE_TransportLoading));
        Check(Loaded()==(trip!=Diving));
        Check(drive.command[1].mResult==(trip==Diving?AIRESULT_Fail:AIRESULT_Success));
        carrier.mCommands.clear();
    }
};
} // namespace retrieve

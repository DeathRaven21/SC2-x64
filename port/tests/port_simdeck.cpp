#include "simload_native.h"
#include "simdeck_fixture.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/CommandCarrierLand.h"

namespace simdeck {
using namespace Moho;
struct Client : World {
    using World::World;
    struct Local : SimArmy {
        CAiBrain brain;
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    struct Make : Factory { using CommandTaskFactory::CarrierLand; };
    CUnitCarrierLand* task=nullptr;
    void Prepare(Trip trip,U i) {
        if (trip==Full) {
            lua_getglobal(L,"brain");Check(army.brain.Attach(LuaObject(L,-1)));lua_settop(L,0);
            u.mArmy=&army;p->SetStorageSlots(2);
        }
        auto& parent=drive.command[0];
        parent.mUnit=&u;parent.mSim=&s;
        v.mPendingCoords=v.GetTransform();
        v.mPendingCoords.position.y=1.f+.125f*(i%11);
        u.mUnknown9AF=trip==Long;
        if (trip==Refuel || trip==GoingUp) u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Refueling;
        else v.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_TransportLoading;
        if (trip==GoingUp) v.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_MovingUp;
        p->mPickupDelay=int(i%4);
        s.mTaskStage.NewThread(&parent,false);
        Check(!CreateCarrierLand(parent,nullptr));
        task=dynamic_cast<CUnitCarrierLand*>(Make{}.CarrierLand(parent,v));
        Check(task && u.mBuildTarget.Get()==&v && u.mUnknown9B2);
    }
    void Inspect(Trip trip,U frame) {
        if (trip==Interrupted && frame==5) v.mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_TransportLoading);
        if (trip==Wait && task->mUnknown24==2) v.mVariable.mLayer=frame<200?LAYER_Sub:LAYER_Land;
        Show(task->mUnknown24);Show(u.mUnitMotion->mCarrierApproach);Show(Bits(u.mUnitMotion->mUnknown5C));
        if (frame==1) {
            Show(task->mDelay);Show(Bits(task->mHeight));
            for (auto q:{task->mPoint,task->mDirection,task->mApproach})
                for (float x:{q.x,q.y,q.z}) Show(Bits(x));
        }
    }
    void Abort() { u.mNavigator->AbortMove(true); }
    void Finish() {
        Show(drive.command[0].mResult);Show(u.mUnitMotion->mCarrierApproach);Show(Bits(u.mUnitMotion->mUnknown5C));
        Show(u.mBuildTarget.Get()!=nullptr);Show(p->mReserved);
    }
};
} // namespace simdeck

int main(int argc,char** argv) {
    Moho::UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    Moho::CUnitCarrierLand blank;
    simdeck::Check(!blank.mBoarded && !blank.mCarrier.Get() && !blank.mHeight && !blank.mDelay);
    return simdeck::Run<simdeck::Client>(argc,argv);
}

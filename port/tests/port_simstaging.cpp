#include "simstaging_native.h"

namespace staging {
struct Client : Platform {
    using Platform::Platform;
    void Prepare(Approach mode,U i) {
        Configure(false);
        auto& parent=drive.command[0];
        parent.mUnit=&u;parent.mSim=&s;
        Check(!CreateCallAirStaging(parent,nullptr) && !CreateCallAirStaging(parent,&v));
        Install();
        if (mode!=Unreserved) Check(p->Reserve(u,i%4));
        if (mode!=Delayed) p->mPending.Insert(&u);
        v.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_TransportLoading;
        if (mode==Submerged) v.mVariable.mLayer=LAYER_Seabed;
        s.mTaskStage.NewThread(&parent,false);
        order.mVariable.mType=UNITCOMMAND_TransportReverseLoadUnits;
        order.mTarget.mEntity.Set(&u);
        // Reverse load enqueues a child and returns a null handle.
        Check(!Factory{}.CreateTask(&parent,u,order));
        Check(dynamic_cast<CUnitCallAirStagingPlatform*>(parent.mThread->mTaskTop));
    }
    void Update(Approach mode,U frame) {
        if (frame==8) p->mPending.Insert(&u);
        if (frame==(mode==Busy?33u:9u)) p->ActivatePending();
        if (mode==Cancelled && frame==5) v.mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_TransportLoading);
        if (Loaded() && mode==Follow && !queued) {
            queued=true;
            cargo.mCommands.emplace_back(&order);
            cargo.mCommands.emplace_back(&later);
            guest.mConstant.mBlueprint=&drive.bp;
            guest.mUnknown9AF=true;
            guest.mUnitVariable.mUnknown20=1LL<<UNITSTATE_LandingOnPlatform;
            order.mUnits.Insert(&guest);
        }
        if (queued && u.HasState(UNITSTATE_ForceSpeedThrough)) guest.mUnitVariable.mUnknown20=0;
        Show(U(u.mUnitVariable.mUnknown20>>32));Show(Bits(u.mUnitMotion->mUnknown5C));
    }
    void Finish() {
        Show(drive.command[0].mResult);Show(U(u.mUnitVariable.mUnknown20>>32));
        Show(Bits(u.mUnitMotion->mUnknown5C));
        cargo.mCommands.clear();
    }
};
} // namespace staging

int main(int argc,char** argv) {
    Moho::UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    Moho::CUnitCallAirStagingPlatform blank;
    staging::Check(!blank.mBoarded && !blank.mPlatform.Get());
    return staging::Run<staging::Client>(argc,argv);
}

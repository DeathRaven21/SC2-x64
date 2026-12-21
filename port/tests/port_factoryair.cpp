#include "factorymove_native.h"
#include "factoryair_fixture.h"

namespace factoryair {
struct AirRun : Run {
    EntityCategory planes;
    AirRun() {
        planes.mSet.Add(1);
        rules.aircraft=&planes;
    }
    void Configure(NavigationManager& manager,const Flight& values) {
        Prepare(manager,values);
        auto& air=part.mAir;
        air.mCanFly=true;air.mWinged=values.winged;
        air.mMaxAirspeed=values.cruise;air.mMinAirspeed=values.low;air.mTurnSpeed=values.maxTurn;
        air.mStartTurnDistance=values.startTurn;air.mBankFactor=values.bankFactor;
        air.mLiftFactor=values.lift;
        auto* gain=values.gain;
        air.mKMove=gain[0];air.mKMoveDamping=gain[1];
        air.mKLift=gain[2];air.mKLiftDamping=gain[3];
        air.mKTurn=gain[4];air.mKTurnDamping=gain[5];
        air.mKRoll=gain[6];air.mKRollDamping=gain[7];
        air.mBankForward=values.forward;air.mCombatTurnSpeed=values.combatTurn;
        air.mTightTurnMultiplier=values.tight;air.mTransportHoverHeight=values.hoverHeight;
        part.mPhysics.mGroundCollisionOffset=values.groundOffset;
        part.mPhysics.mWobbleFactor=values.wobble;part.mPhysics.mWobbleSpeed=values.wobbleSpeed;
        part.mPhysics.mElevation=values.elevation;
        auto* h=values.hull;
        part.mSizeX=h[0];part.mSizeY=h[1];part.mSizeZ=h[2];
        part.mAverageDensity=h[3];part.mFallingDensity=h[4];
        part.mInertiaTensorX=h[5];part.mInertiaTensorY=h[6];part.mInertiaTensorZ=h[7];
        part.mCollisionOffsetX=h[8];part.mCollisionOffsetY=h[9];part.mCollisionOffsetZ=h[10];
        part.REntityBlueprint::PostLoad();
        air.PostLoad(part);
        part.mFootprint.mOccupancyCaps=16;
    }
    void Fly(NavigationManager& manager,Unit& u) {
        Check(u.mUnknown9AF && u.mUnitMotion && u.mNavigationAgent && u.mCommandQueue->Front());
        Check(dynamic_cast<CAiNavigatorAir*>(u.mNavigator));
        Check(!vm.Run("release()","@launch"));
        auto goal=u.mCommandQueue->Front()->mVariable.mTarget.mPosition;
        Show(Raw(goal.x));Show(Raw(goal.z));
        for (U i=0;i<512;++i) {
            Advance(manager,u);
            const auto& a=*u.mNavigationAgent;
            const auto& m=*u.mUnitMotion;
            const auto& t=u.GetTransform();
            Show(bool(u.mCommandQueue->Front()));Show(U(u.mNavigator->GetStatus()));
            Show(a.mUnknown28);Show(a.mMotionFlags&1);Show(a.mPositionFlags&3);
            Show(U(u.mVariable.mLayer));Show(U(m.mHorizontal));Show(U(m.mVertical));
            Show(U(m.mTurn));Show(U(m.mLastIdleTick));
            for (auto f:{t.position.x,t.position.y,t.position.z,t.rotation.w,t.rotation.x,
                         t.rotation.y,t.rotation.z,m.mVelocity.x,m.mVelocity.z,
                         m.mTargetAltitude,m.mVerticalOffset,u.mGuardState->goalMargin}) Show(Raw(f));
            if (!u.mCommandQueue->Front()) break;
        }
        Check(!u.mCommandQueue->Front() && u.mNavigator->IsIdle());
        Check(u.mNavigationAgent->mUnknown28==5 && u.mVariable.mLayer==LAYER_Air);
        auto position=u.GetPosition();
        float dx=position.x-goal.x,dz=position.z-goal.z;
        Check(dx*dx+dz*dz<1.f);
        Show(Raw(dx*dx+dz*dz));
    }
    void Test(const Sample&) {
        Flight values;
        Produce(values,values.type,[&](NavigationManager& manager) { Configure(manager,values); },
                [&](NavigationManager& manager,Unit& u) { Fly(manager,u); });
        sim.mPathGrids=&paths;
    }
};
} // namespace factoryair
int main(int argc,char** argv) {
    factorymove::ReadCount(argc,argv);
    return unitspawn::Cases<factoryair::AirRun>(argc,argv);
}
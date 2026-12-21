#pragma once
#include "simrefuel_native.h"
#include "../src/moho/UnitNavigation.h"

namespace refuel {
struct FlightClient : Client {
    using Client::Client;
    static constexpr bool flying=true;
    CRandomStream rng;
    std::unique_ptr<CUnitMotion> motion;
    void Start(Service kind,U i) {
        PrepareFlight(kind,i);
        Order(kind);
    }
    void PrepareFlight(Service kind,U i) {
        drive.heights=HeightMap(terrainSize,terrainSize);
        drive.heights.UpdateRanges({0,0,terrainSize,terrainSize});
        Prepare(kind,i);
        rng.mTwister.Seed(8271+i);
        s.mRandom=&rng;
        float altitude=3.f+.25f*(i%9);
        auto& bp=drive.bp;
        bp.mPhysics.mMotionType=RULEUMT_Air;
        bp.mPhysics.mElevation=altitude;
        bp.mAir.mCanFly=true;
        bp.mAir.mBankFactor=.625f;
        bp.mAir.mTurnSpeed=3.f;
        bp.mAir.mStartTurnDistance=2.f;
        bp.mInertiaTensorX=bp.mInertiaTensorY=bp.mInertiaTensorZ=1;
        bp.mFallingDensity=bp.mAverageDensity=1;
        u.mVariable.mLayer=LAYER_Air;
        u.mVariable.mTransform28.position.y=altitude;
        u.mVariable.mTransform44=u.GetTransform();
        u.mPendingCoords=u.GetTransform();
        u.mUnitVariable.mMovement=RULEUMT_Air;
        u.mUnknown9AF=true;
        auto& values=u.GetAttributes().mValues;
        values[1]=altitude;
        values[2]=values[4]=values[5]=values[6]=1;
        motion=CUnitMotion::Create(u);
        u.mUnitMotion=motion.get();
        UnregisterUnitNavigation(u);
        RegisterUnitNavigation(u);
        drive.agents[0]=u.mNavigationAgent;
        Check(u.mUnitVariable.mPathMove==PMT_Air);
        cargo.mCommands.emplace_back(&order);
    }
    void Update(Service kind,U frame,U ticks) {
        Client::Update(kind,frame,ticks);
        TraceFlight();
    }
    void CheckLaunch() {
        Check(u.mVariable.mLayer==LAYER_Air && !u.HasState(UNITSTATE_Refueling));
        Check(!p->mUsed && !Loaded());
        Check(u.GetPosition().y>0 && u.GetPosition().y<32.f);
    }
    void TraceFlight() {
        Show(U(u.mVariable.mLayer));
        Show(Bits(u.GetPosition().y));
        auto& v=u.mBody->mVelocity;
        for (float x:{v.x,v.y,v.z}) Show(Bits(x));
        Show(motion->mCarrierApproach);
        Show(Bits(motion->mTargetAltitude));
        Show(U(motion->mVertical));Show(U(motion->mTargetLayer));Show(U(motion->mState));
        Show(U(air.mStatus));Show(air.mUnknown84);
    }
};
} // namespace refuel

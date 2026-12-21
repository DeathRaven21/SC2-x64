#pragma once
#include "factoryqueue_native.h"
#include "factorymove_fixture.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/UnitContacts.h"
#include "../src/moho/UnitMotion.h"

namespace factorymove {
struct Run : Driver {
    UnitContactIndex contacts;
    Run() {
        Check(!vm.Run(prepare,"@release"));
        if (supplied) Check(!vm.Run(useRates,"@useRates"));
        occupancy.contacts=&contacts;
    }
    void Prepare(NavigationManager& manager,const Scenario& s) {
        sim.mTick=0;
        auto& path=manager.Paths();
        for (U layer=0;layer<=s.Field();++layer) {
            std::memcpy(path.CreateCosts(EPathMoveType(layer),32,32),s.costs,sizeof s.costs);
            std::memset(path.CreateRegions(EPathMoveType(layer),32,32),1,sizeof s.costs);
        }
        path.InitializeSolvers();
        sim.mPathGrids=&path.Grids();
        bp.mEconomy.mInitialRallyX=s.x;bp.mEconomy.mInitialRallyZ=s.z;
        part.mFootprint={1,1,1,0,0,-50,50};
        auto& physics=part.mPhysics;
        physics.mMaxAcceleration=s.accel;physics.mMaxBrake=s.brake;
        physics.mMaxSpeed=s.speed;physics.mTurnRate=s.turn;
        physics.mTurnRadius=s.turnRadius;physics.mTurnFacingRate=s.turnFacing;
        physics.mMaxSpeedReverse=s.reverse;physics.mMaxSteerForce=s.steer;
        physics.mRotateOnSpot=s.rotate;physics.mRotateOnSpotThreshold=s.threshold;
        physics.mCollisionPushClass=s.pushClass;physics.mCollisionPushable=s.push;
        physics.mCollisionSoftResolve=s.soft;
        part.mDefense.mHealth=s.health;part.mDefense.mMaxHealth=s.maxHealth;
        auto& nav=part.mNavigation;
        nav.mFootprintSizeZ=1;nav.mRadius=s.radius;nav.mMaxRepulseForce=s.repulse;
        nav.mRepulseRange=s.range;nav.mPathGoalRadius=s.goal;
        nav.mGroundFriction=s.friction;nav.mIgnoreNeighbors=s.ignore;
        if (water) {
            map.SetWater(true,9);
            sim.mWaterChecks=true;
            s.FillWater(heights.Data());
            bp.mFootprint.mOccupancyCaps=8;
            part.mFootprint.mOccupancyCaps=s.Layers();
            physics.mBackUpDistance=s.reverseDistance;physics.mBankingSlope=s.bank;
            physics.mCatchUpAcc=s.catchUp;physics.mDiveSurfaceSpeed=s.diveSpeed;
            physics.mElevation=s.elevation;physics.mLayerChangeOffsetHeight=s.layerOffset;
            physics.mLayerTransitionDuration=s.transition;physics.mRollDamping=s.rollDamping;
            physics.mRollStability=s.rollStability;physics.mWobbleFactor=s.wobble;
            physics.mWobbleSpeed=s.wobbleSpeed;physics.mRotateBodyWhileMoving=s.rotateBody;
        }
        if (supplied) {
            bp.mEconomy.mBuildEnergyCostMultiplier=s.energyScale;
            bp.mEconomy.mBuildMassCostMultiplier=s.massScale;
            bp.mEconomy.mBuildTimeMultiplier=s.scale;
            bp.mBuild.mFinishBuildAnimDelay=s.delay;bp.mBuild.mFinishBuildRolloffDelay=s.rolloff;
            auto& excluded=bp.mBuild.mExcludedBuildModifiers.mSet;
            excluded.Remove(1);
            if (s.excluded) excluded.Add(1);
        }
    }
    void Advance(NavigationManager& manager,Unit& u) {
        ++sim.mTick;
        army.stages[0].Tick();
        sim.mTaskStage.Tick();sim.mStage96C.Tick();
        manager.Tick(.1f);
        manager.Paths().Update(unsigned(sim.mTick));
        sim.mStage958.Tick();
        u.ApplyPending();
    }
    void Follow(NavigationManager& manager,Unit& u) {
        Check(u.mUnitMotion && u.mNavigator && u.mNavigationAgent && u.mCommandQueue->Front());
        Check(!vm.Run("release()","@launch"));
        const auto destination=u.mCommandQueue->Front()->mVariable.mTarget.mPosition;
        for (int i=0;i<(water?512:160);++i) {
            Advance(manager,u);
            const auto& a=*u.mNavigationAgent;
            const auto& m=*u.mUnitMotion;
            const auto& t=u.GetTransform();
            Show(bool(u.mCommandQueue->Front()));Show(U(u.mNavigator->GetStatus()));
            Show(a.mUnknown28);Show(a.mMotionFlags&1);Show(a.mPositionFlags&3);
            if (water) Show(U(u.mVariable.mLayer));
            Show(U(m.mHorizontal));Show(U(m.mLastIdleTick));
            for (float f:{t.position.x,t.position.y,t.position.z,t.rotation.w,t.rotation.x,
                          t.rotation.y,t.rotation.z,m.mVelocity.x,m.mVelocity.z}) Show(Raw(f));
            if (!u.mCommandQueue->Front()) break;
        }
        auto p=u.GetPosition();
        float dx=p.x-destination.x,dz=p.z-destination.z;
        Check(!u.mCommandQueue->Front() && dx*dx+dz*dz<.25001f);
        if (water) {
            auto type=u.mUnitVariable.mMovement;
            bool amphibious=type==RULEUMT_Amphibious;
            bool surface=type==RULEUMT_Hover || type==RULEUMT_AmphibiousFloating;
            auto layer=amphibious?LAYER_Seabed:LAYER_Water;
            if (coast && (amphibious || surface)) layer=LAYER_Land;
            Check(u.mVariable.mLayer==layer);
        }
    }
    void Test(const Sample&) {
        Scenario s;
        Produce(s,s.type,[&](NavigationManager& manager) { Prepare(manager,s); },
                    [&](NavigationManager& manager,Unit& u) { Follow(manager,u); });
        sim.mPathGrids=&paths;
    }
};
} // namespace factorymove
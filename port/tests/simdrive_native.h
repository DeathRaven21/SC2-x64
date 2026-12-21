#pragma once
#include "simnav_native.h"
#include "simdrive_fixture.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/UnitContacts.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace simdrive {
struct Parent final : CCommandTask {
    int Execute() override { return kTaskDone; }
};
struct Driver : simnav::Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    RUnitBlueprint bp{"drive",&spec};
    HeightMap heights{w,h};
    STIMap terrain{heights};
    CAiNavigatorLand nav[3];
    CUnitMotion motion[3]{CUnitMotion(game.u[0]),CUnitMotion(game.u[1]),CUnitMotion(game.u[2])};
    UnitContactIndex contacts;
    gpg::BitArray2D ground,water;
    BuildOccupancy space{terrain,ground,water};
    Parent command[3];
    Driver(const simbeat::Trial& t,const Map& map) : simnav::Native(t,map) {
        game.sim.mMap=&terrain;
        space.contacts=&contacts;game.sim.mOccupancy=&space;
        bp.mPhysics.mMaxSpeed=3;
        bp.mSizeX=bp.mSizeZ=1;
        bp.mFootprint={1,1,1,0,0,-50,50};
    }
    void Begin(U j,Cell p,Cell goal,bool direct=true,CAiNavigatorImpl* navigator=nullptr) {
        auto& u=game.u[j];
        auto& s=game.sim;
        u.mArmy=game.armies;
        u.mConstant.mBlueprint=&bp;
        u.mVariable.mLayer=LAYER_Land;
        u.mUnitVariable.mMovement=RULEUMT_Land;
        u.mUnitVariable.mPathMove=EPathMoveType(0);
        u.mVariable.mTransform28={{1,0,0,0},{p.x+.5f,0,p.z+.5f}};
        u.mNavigationAgent=agents[j];
        if (!navigator) navigator=&nav[j];
        u.mNavigator=navigator;
        u.mUnitMotion=&motion[j];
        motion[j].mSurfaceOffset=0; // CUnitMotion::Create on land (0x7b2470)
        navigator->mUnit=&u;
        u.mActor=std::make_unique<CAniActor>();
        u.mVariable.mUnknown1C[0]=22.25f;u.mVariable.mUnknown1C[1]=62.f;
        u.GetAttributes().mValues[24]=2.75f;
        u.GetAttributes().mValues[2]=.625f;
        u.mUnitVariable.mUnknown04[2]=int(j*4);
        if (direct) {
            command[j].mSim=&s;
            command[j].mUnit=&u;
            s.mTaskStage.NewThread(&command[j],false);
            Check(CreateMoveTask(command[j],{goal.x+.5f,0,goal.z+.5f},false));
        }
        s.mStage96C.NewThread(navigator,false);
        s.mStage958.NewThread(&u,false);
    }
    bool Record(U j) {
        auto& u=game.u[j];
        // Fixed carriers deliberately disconnect their original motion controller.
        auto& m=u.mUnitMotion ? *u.mUnitMotion:motion[j];
        auto& a=*agents[j];
        auto& p=u.GetTransform();
        Show(command[j].mResult);Show(command[j].mThread!=nullptr);
        Show(u.mNavigator->GetStatus());Show(a.mUnknown28);Show(a.mMotionFlags&1);Show(a.mPositionFlags&3);
        Show(U(u.mUnitVariable.mUnknown20));Show(U(m.mHorizontal));Show(U(m.mLastIdleTick));
        for (float f:{p.position.x,p.position.y,p.position.z,p.rotation.w,p.rotation.x,
                      p.rotation.y,p.rotation.z,m.mVelocity.x,m.mVelocity.z}) Show(Bits(f));
        Show(U(u.mLastTick));Show(Bits(u.mGuardState->goalMargin));
        Show(U(u.mUnitVariable.mUnknown04[2]));Show(u.mVariable.mUnknown116);
        Show(Bits(u.mVariable.mUnknown1C[0]));Show(u.mUnitVariable.mFlags68[2]);
        auto& actor=u.mActor->mPose->mTransform;
        for (float f:{actor.position.x,actor.position.y,actor.position.z,actor.rotation.w,
                      actor.rotation.x,actor.rotation.y,actor.rotation.z}) Show(Bits(f));
        return command[j].mThread!=nullptr;
    }
};
} // namespace simdrive

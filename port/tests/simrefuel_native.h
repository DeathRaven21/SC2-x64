#pragma once
#include "simstaging_native.h"
#include "simrefuel_fixture.h"
#include "scm_fixture.h"
#include "../src/moho/CommandRefuel.h"
#include "../src/moho/PhysBody.h"
#include "../src/moho/ScmResource.h"

namespace refuel {
using namespace Moho;
static std::shared_ptr<RScmResource> mesh;
struct Client : staging::Platform {
    using Platform::Platform;
    struct Make : Factory { using CommandTaskFactory::Refuel; };
    CUnitRefuel* task=nullptr;
    static constexpr bool flying=false;
    void Start(Service kind,U i) {
        Prepare(kind,i);
        Order(kind);
    }
    void Prepare(Service kind,U i) {
        Configure(Deck(kind));
        if (!Deck(kind)) {
            auto pose=std::make_shared<CAniPose>(.75f,mesh);
            v.mActor=std::make_unique<CAniActor>(pose,pose);
            pad.mTransport.mTransportBoneSets={{"one",{"joint_1"}}};
            drive.bp.mTransport.mAttachType="one";
        }
        drive.bp.mAir.mMaxAirspeed=3.25f+.25f*(i%7);
        v.mPendingCoords=v.GetTransform();
    }
    void Order(Service kind) {
        auto& parent=drive.command[0];
        parent.mUnit=&u;parent.mSim=&s;
        Check(!CreateRefuel(parent,nullptr) && !CreateRefuel(parent,&v));
        Install();
        v.mVariable.mUnknown114=true;
        Check(!CreateRefuel(parent,&v));
        v.mVariable.mUnknown114=false;
        if (kind==PadGuard) u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Guarding;
        if (kind==CarrierPatrol) u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Patrolling;
        if (kind==CarrierFull || kind==CarrierPatrol) p->SetStorageSlots(2);
        if (kind==PadGuard || kind==PadBusy) drive.bp.mTransport.mAttachType="absent";
        if (kind==Underwater) v.mVariable.mLayer=LAYER_Sub;
        if (kind==CarrierRise) v.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_MovingUp;
        s.mTaskStage.NewThread(&parent,false);
        auto* child=Deck(kind)?Make{}.Refuel(parent,v):Make{}.CreateTask(&parent,u,order);
        task=dynamic_cast<CUnitRefuel*>(child);
        Check(task && task->mCarrier==Deck(kind));
    }
    void Abort() { u.mNavigator->AbortMove(true); }
    void Update(Service kind,U frame,U ticks) {
        if (frame==25 && kind==PadBusy) drive.bp.mTransport.mAttachType="one";
        if (frame==25 && kind==CarrierFull) p->SetStorageSlots(4);
        if (frame==4 && kind==Stale) v.mVariable.mUnknown115=true;
        if (ticks) {
            if (kind==PadDive) v.mVariable.mLayer=LAYER_Sub;
            u.mUnitVariable.mUnknown2C[0]=ticks<=12?.99f:1.f;
            u.mVariable.mUnknown1C[0]=(ticks>12 && ticks<=26)?61.f:62.f;
        }
        if (ticks && (kind==PadWaiting || kind==CarrierWait) && !queued) {
            queued=true;
            if (!cargo.Front()) cargo.mCommands.emplace_back(&order);
            if (!Deck(kind)) cargo.mCommands.emplace_back(&later);
            guest.mConstant.mBlueprint=&drive.bp;
            guest.mUnknown9AF=true;
            guest.mUnitVariable.mUnknown20=1LL<<UNITSTATE_Refueling;
            order.mUnits.Insert(&guest);
        }
        if (queued && u.HasState(UNITSTATE_ForceSpeedThrough)) guest.mUnitVariable.mUnknown20=0;
        Show(u.HasState(UNITSTATE_Refueling));
        Show(task->mUnknown24);Show(task->mReserved);
        Show(U(u.mUnitVariable.mUnknown20>>32));Show(Bits(u.mUnitMotion->mUnknown5C));
        Show(U(p->mAttached.size()));Show(p->mPickupDelay);
    }
    void Finish() {
        Show(drive.command[0].mResult);Show(U(u.mUnitVariable.mUnknown20>>32));
        Show(Bits(u.mUnitMotion->mUnknown5C));Show(U(p->mAttached.size()));
        if (u.mBody) {
            auto& q=u.mBody->mRotation;
            auto& vel=u.mBody->mVelocity;
            for (float x:{q.w,q.x,q.y,q.z,vel.x,vel.y,vel.z}) Show(Bits(x));
        } else for (U i=0;i<7;++i) Show(0);
        cargo.mCommands.clear();
        if (u.mBody) {
            u.mUnitMotion->SetLaunch({.5f,-.5f,-.5f,.5f},{2.f,-3.25f,.875f});
            auto& q=u.mBody->mRotation;
            auto& vel=u.mBody->mVelocity;
            for (float x:{q.w,q.x,q.y,q.z,vel.x,vel.y,vel.z}) Show(Bits(x));
        }
        Check(!u.HasState(UNITSTATE_Refueling));
    }
};
} // namespace refuel

template<class Client> int TestRefuel(int argc,char** argv,int (*run)(int,char**)=refuel::Run<Client>) {
    Moho::UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    Moho::CUnitRefuel blank;
    refuel::Check(!blank.mCarrier && !blank.mReserved && !blank.mPlatform.Get());
    refuel::GeneratePad();
    auto& data=scmtest::file;
    refuel::mesh=Moho::RScmResource::Create("stage.scm",gpg::CopyMemBuffer(data.data(),unsigned(data.size())));
    refuel::Check(refuel::mesh!=nullptr);
    int result=run(argc,argv);
    refuel::mesh.reset();
    return result;
}

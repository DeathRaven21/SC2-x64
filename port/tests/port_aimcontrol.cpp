#include "aim_runtime.h"
#include "../src/moho/AnimConsole.h"
#include "blueprint_types.h"

namespace aimtest {
struct Native : NativeRuntime {
    using NativeRuntime::NativeRuntime;
    std::unique_ptr<CAimManipulator> controller;
    static void Setup() {
        Console local;
        {
            AnimCommands commands(local);
            for (auto* name:variables) {
                auto* c=Console::Get().Find(name);
                Check(c && local.Find(name));
                std::printf("%s %s\n",c->Name(),c->Help());
            }
        }
        for (auto* name:variables) Check(!local.Find(name));
        Check(CAimManipulator::useAltBallistics);
        CAimManipulator::RegisterTypes();
        auto* t=bptest::Describe<CAimManipulator>();
        auto val=t->NewRef();
        Check(val.mObj && val.mType==t);
        val.Delete();
        auto nullRef=gpg::REF_MakeDynamic<CAimManipulator>(nullptr);
        Check(!nullRef.mObj && nullRef.mType==t);
        alignas(CAimManipulator) unsigned char temp[sizeof(CAimManipulator)];
        auto construct=reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,void*)>(t->mFuncs[3]);
        auto destroy=reinterpret_cast<void(*)(void*)>(t->mFuncs[5]);
        Check(construct(&val,temp)==&val && val.mObj==temp && val.mType==t);
        destroy(temp);
    }
    static void Done() { Check(!CScriptEvent::InstanceCount()); }
    void Configure() {
        const auto& d=data;
        controller=std::make_unique<CAimManipulator>(*weapon,sim,d.label,d.yaw,d.pitch,d.bone);
        auto& a=*controller;
        Check(a.mWeapon.Get()==weapon.get() && a.mUnit.Get()==&unit && a.mSim==&sim);
        Check(a.mBlueprint==&bp && a.mPhysics==(d.hasPhysics ? &projectile.mPhysics:nullptr));
        Check(!weapon->mAimReady && a.mEnabled && a.mAimEnabled && a.Table().State()==L);
        auto ref=static_cast<CScriptObject&>(a).GetDerivedObjectRef();
        Check(ref.mObj==&a && ref.mType==gpg::RTYPE_Of<CAimManipulator>());
        Show(a.mAimBone);
        Print(a.mYawCenter);Print(a.mYawRange);Print(a.mYawStep);
        Print(a.mPitchCenter);Print(a.mPitchRange);Print(a.mPitchStep);
        if (auto* bone=unit.mActor->mPrevious->Bone(a.mAimBone)) {
            bone->mWorld={{.8f,0,.6f,0},{3,2,4}};
            bone->mFlags&=~CAniPoseBone::Dirty;
        }
        a.SetAngles(.5f,-.375f);
        float speed=-3;
        int saved=a.mAimBone;
        a.mAimBone=-1;
        Print(a.AimDirection(weapon->mTarget,speed));Print(speed);
        a.mAimBone=saved;
    }
    void Update(Tick t) {
        auto& a=*controller;
        const U j=t.j;
        a.mFrozen=j==4;
        a.mAimEnabled=j!=6;
        unit.mVariable.mUnknown114=j==7;
        unit.mVariable.mUnknown115=j==8;
        unit.mUnitVariable.mUnknown04[2]=j==9;
        unit.mUnitVariable.mUnknown20=j==10 ? 1ll<<(47+(data.i&1)):0;
        if (!j) weapon->mTarget=CAiTarget(t.point);
        else if (j==11 || j==12) weapon->mTarget=CAiTarget();
        else {
            target.mVariable.mTransform28.position=t.point;
            target.mVariable.mTransform44.position=t.point-t.velocity;
            weapon->mTarget.mType=AITARGET_Entity;
            weapon->mTarget.mEntity.Set(j==5 ? nullptr:&target);
        }
        float speed=-1;
        if (weapon->mTarget.IsValid()) {
            Print(a.AimDirection(weapon->mTarget,speed));Print(speed);
        }
        a.SetHeadingOffset(t.offset);
        if (j) a.SetLimits(-3.1415927f,j&1 ? 3.1415927f:2.f,t.step,-.7f,.65f,t.step*.75f);
        a.mResetPoseTime=t.delay;
        if (j==12) a.mResetPoseTimer=0;
        a.Update();
        Show(a.mSet);Show(a.mReady);Show(a.mTracking);
        Show(a.mResetPoseTimer);Show(weapon->mAimReady);Show(weapon->mHasFiringSolution);
        Show(weapon->mTrajectoryClear);Print(weapon->mAimDirection);Print(weapon->mAimSpeed);
        Print(a.mYaw);Print(a.mPitch);Print(a.mYawRotation);Print(a.mPitchRotation);
        for (int i=0;i<2;++i) Print(unit.CurrentPose()->Bone(i)->mLocal.rotation);
    }
    void Finish() {
        lua_getglobal(L,"weapon");
        lua_getfield(L,-1,"log");
        std::printf("%s",lua_tostring(L,-1));
        lua_settop(L,0);
        if (data.i&1) {
            weapon.reset();
            Check(!controller->mWeapon.Get());
            controller->Update();
            Check(!controller->mSet && !controller->mReady);
        }
        controller.reset();
        if (weapon) Check(weapon->mAimReady && !weapon->mWeakHead);
        Check(unit.mActor->mManipulators.Empty());
    }
};
} // namespace aimtest
int main(int argc,char** argv) {
    return aimtest::Cases<aimtest::Native>(argc>1?std::atoi(argv[1]):256);
}

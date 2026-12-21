#include "../src/moho/AiBuilder.h"
#include "../src/moho/BuilderArm.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/EntityScript.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "builderarm_fixture.h"
extern "C" {
#include <lua.h>
}

namespace builderarm {
using namespace Moho;
using namespace gpg;
struct Builder final : CAiBuilderImpl {
    bool ready=true;
    Vector3 target{};
    bool IsEnabled() const override { std::abort(); }
    bool HasBuildCommand() const override { std::abort(); }
    Vector3 BuildPosition() const override { return target; }
    void SetArmReady(bool value) override { ready=value; }
};
struct Native {
    static void Init() {
        BUILDERARM_RegisterTypes();
        bptest::Describe<IAniManipulator>();
        auto* t=bptest::Describe<CBuilderArmManipulator>();
        auto value=t->NewRef();
        Check(value.mObj && value.mType==t);
        value.Delete();
        auto nullRef=REF_MakeDynamic<CBuilderArmManipulator>(nullptr);
        Check(!nullRef.mObj && nullRef.mType==t);
        alignas(CBuilderArmManipulator) unsigned char data[sizeof(CBuilderArmManipulator)];
        auto construct=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
        auto destroy=reinterpret_cast<void(*)(void*)>(t->mFuncs[5]);
        Check(construct(&value,data)==&value && value.mObj==data && value.mType==t);
        destroy(data);
    }
    static void Done() { Check(!CScriptEvent::InstanceCount()); }
    ScriptState vm;
    Sim sim;
    CAniPose pose,aim;
    Builder builder;
    std::unique_ptr<Unit> actor;
    std::unique_ptr<CBuilderArmManipulator> arms[3];
    void Configure(U k) {
        auto& bytes=scmtest::file;
        auto mesh=RScmResource::Create("arm.scm",CopyMemBuffer(bytes.data(),U(bytes.size())));
        Check(mesh!=nullptr);
        pose=CAniPose(1,mesh);
        aim=pose;
        auto state=sim.mLua=vm.Get();
        CScriptObject::Register(state);
        Check(!vm.Run(init,"@fixture"));
        actor=std::make_unique<Unit>(&sim);
        actor->mActor=std::make_unique<CAniActor>(
            CAniActor::Pose(CAniActor::Pose{},&pose),CAniActor::Pose(CAniActor::Pose{},&aim));
        actor->mBuilder=&builder;
        lua_getglobal(state,"unit");
        Check(actor->CScriptObject::Attach(LuaObject(state,-1)));
        lua_settop(state,0);
        Check(IAniManipulator::Prototype(state).State()==state);
        CallEntityMethod(*actor,"disabled");
        CallEntityMethod(*actor,"missing");
        Check(!vm.Run("function unit:bad() error('bad hook') end","@fixture"));
        int top=lua_gettop(state);
        CallEntityMethod(*actor,"bad");
        Check(lua_gettop(state)==top);
        for (U i=0;i<3;++i) {
            int yaw=i,pitch=i+1,bone=k%3==1?-1:int(i+2);
            if (i==0 && k%3==2) pitch=bone=-1;
            arms[i]=std::make_unique<CBuilderArmManipulator>(*actor,sim,yaw,pitch,bone);
            auto* a=arms[i].get();
            Check(a->mUnit.Get()==actor.get() && a->mController==actor->mActor.get() && a->mSim==&sim);
            Check(!builder.ready && a->mEnabled && a->Table().State()==state);
            auto ref=static_cast<CScriptObject*>(a)->GetDerivedObjectRef();
            Check(ref.mObj==a && ref.mType==RTYPE_Of<CBuilderArmManipulator>());
            Print(a->mYawCenter);
            Show(a->mAimBone);
            if (i==2) Check(a->AddBone(4)==2);
            for (auto& b:a->mBones) { Show(b.index); Show(b.flags); }
        }
        for (int i:{1,2,0,2}) {
            arms[i]->SetPriority((k+i)%3);
            auto& head=actor->mActor->mManipulators;
            for (auto* p=head.mNext;p!=&head;p=p->mNext) {
                auto* entry=static_cast<IAniManipulator::Link*>(p)->owner;
                Show(entry==arms[0].get()?0:entry==arms[1].get()?1:2);
            }
        }
        arms[0]->SetAngles(.5f,-.25f);
        for (int j=0;j<5;++j) Show(pose.Bone(j)->mFlags);
    }
    void Tick(V target,Limits input,bool dead) {
        auto& a=*arms[0];
        builder.target={target.x,target.y,target.z};
        actor->mVariable.mUnknown115=dead;
        a.SetLimits(input.ymin,input.ymax,input.ystep,input.pmin,input.pmax,input.pstep);
        Print(a.mYawCenter); Print(a.mYawRange); Print(a.mYawStep);
        Print(a.mPitchCenter); Print(a.mPitchRange); Print(a.mPitchStep);
        Print(a.AimDirection(builder.target));
        a.Update();
        Show(a.mSet); Show(a.mReady); Show(a.mTracking); Show(builder.ready);
        Print(a.mYaw); Print(a.mPitch);
        for (int j=0;j<2;++j) { scmtest::Words(&pose.Bone(j)->mLocal.rotation,16); Show(pose.Bone(j)->mFlags); }
    }
    void Finish() {
        auto state=vm.Get();
        lua_getglobal(state,"unit");
        lua_getfield(state,-1,"log");
        std::printf("%s",lua_tostring(state,-1));
        lua_settop(state,0);
        arms[0].reset();
        arms[1].reset();
        auto controller=std::move(actor->mActor);
        actor.reset();
        Check(!arms[2]->mUnit.Get() && !arms[2]->mLink.Empty());
        arms[2]->Update();
        arms[2].reset();
        Check(controller->mManipulators.Empty());
    }
};
} // namespace builderarm
int main(int argc,char** argv) {
    return builderarm::Cases<builderarm::Native>(argc>1?std::atoi(argv[1]):128);
}

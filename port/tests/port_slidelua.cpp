#include "../src/moho/SlideManipulator.h"
#include "manip_native.h"
#include "slidelua_fixture.h"

namespace maniptest {
using Slide=CSlideManipulator;
struct Native final : NativeRig<Slide,SlideLuaBindings> {
    using NativeRig::NativeRig;
    void Save(FILE* f) {
        Slide x;
        x.mCurrent={Initial(k),Initial(k+1),Initial(k+2)};
        x.mGoal={Initial(k+3),Initial(k+4),Initial(k+5)};
        x.mMaxSpeed=Initial(k+6);x.mSpeed=Initial(k+7);
        x.mAcceleration=Initial(k+8);x.mDeceleration=Initial(k+9);
        x.mWorldUnits=k&2;
        SaveRig(f,x);
    }
    static void Values(Slide& x) {
        for(float v:{x.mCurrent.x,x.mCurrent.y,x.mCurrent.z,x.mGoal.x,x.mGoal.y,x.mGoal.z,
                     x.mMaxSpeed,x.mSpeed,x.mAcceleration,x.mDeceleration}) Emit(Bits(v));
    }
    void Load(FILE* f) {
        Slide x;
        LoadRig(f,x);
        Check(x.mWorldUnits==bool(k&2));
        Values(x);
    }
    void Create() {
        unit.mActor->mPose->mScale=Scale(k);
        CreateRig(setup);
    }
    void Tick(U j) {
        if (auto* action=Action(j)) Run(action);
        auto& first=m->mBones[0];
        if (j==8) first.flags&=0x7fff;
        if (j==9) first.flags|=0x8000;
        Emit(m->mSet);
        Emit(m->ShouldDecelerate());
        m->Update();
        Emit(m->mSet);Emit(m->mWorldUnits);
        Values(*m);
        auto& b=*unit.mActor->mPose->Bone(first.index);
        Emit(b.mFlags);
        auto& t=b.mLocal.position;
        for(float v:{t.x,t.y,t.z}) Emit(Bits(v));
    }
    void Finish() {
        Run(destroy);
        lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
        Check(!lua_gettop(L) && unit.mActor->mManipulators.Empty());
    }
};
} // namespace maniptest

int main(int argc,char** argv) {
    return maniptest::Cases<maniptest::Native>(argc,argv,"slidelua64.tmp");
}

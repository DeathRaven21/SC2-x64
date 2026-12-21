#include "../src/moho/RotateManipulator.h"
#include "manip_native.h"
#include "rotlua_fixture.h"

namespace maniptest {
using Rot=CRotateManipulator;
struct Native final : NativeRig<Rot,RotateLuaBindings> {
    using NativeRig::NativeRig;
    void Save(FILE* f) {
        Rot x;
        x.mHasGoal=k&1;x.mSpinDown=k&2;
        x.mAxis={Initial(k),Initial(k+1),Initial(k+2)};
        x.mAngle=Initial(k+3);x.mGoal=Initial(k+4);
        x.mSpeed=Initial(k+5);x.mTargetSpeed=Initial(k+6);x.mAccel=Initial(k+7);
        x.mFollowBone=int(k)-1;
        SaveRig(f,x);
    }
    static void Values(Rot& x) {
        for(float v:{x.mAxis.x,x.mAxis.y,x.mAxis.z,x.mAngle,x.mGoal,x.mSpeed,x.mTargetSpeed,x.mAccel})
            Emit(Bits(v));
        Emit(U(x.mFollowBone));
    }
    void Load(FILE* f) {
        Rot x;
        LoadRig(f,x);
        Check(x.mHasGoal==bool(k&1) && x.mSpinDown==bool(k&2));
        Values(x);
    }
    void Create() { CreateRig(setup); }
    void Tick(U j) {
        if (auto* action=Action(j)) Run(action);
        auto& first=m->mBones[0];
        if (j==8) first.flags&=0x7fff;
        if (j==9) first.flags|=0x8000;
        m->Update();
        Emit(m->mSet);Emit(m->mHasGoal);Emit(m->mSpinDown);
        Values(*m);
        auto& b=*unit.mActor->mPose->Bone(first.index);
        Emit(b.mFlags);
        auto& q=b.mLocal.rotation;
        for(float v:{q.w,q.x,q.y,q.z}) Emit(Bits(v));
    }
};
} // namespace maniptest

int main(int argc,char** argv) {
    return maniptest::Cases<maniptest::Native>(argc,argv,"rotlua64.tmp");
}

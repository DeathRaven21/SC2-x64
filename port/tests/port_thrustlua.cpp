#include "../src/moho/ThrustManipulator.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/RotationMath.h"
#include "manip_native.h"
#include "thrustlua_fixture.h"

namespace maniptest {
using Thrust=CThrustManipulator;
struct Native final : NativeRig<Thrust,ThrustLuaBindings> {
    using NativeRig::NativeRig;
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    RUnitBlueprint bp{"plane",&spec};
    CUnitMotion motion{unit};
    void Save(FILE* f) {
        Emit(Bits(float(draw::Atan2(Sample(k),Sample(k+1)))));
        Thrust x;
        x.mUnit.Set(k&1 ? &unit:nullptr);
        x.mLabel="Thruster";
        x.mBone=int(k)-2;
        x.mUnknownA8=k&2;
        x.mMinimum={Sample(k),Sample(k+1),Sample(k+2)};
        x.mMaximum={Sample(k+3),Sample(k+4),Sample(k+5)};
        x.mTurnForceMult=Sample(k+6);
        x.mTurnSpeed=Sample(k+7);
        x.mForward={Sample(k+8),Sample(k+9),Sample(k+10)};
        x.mCurrent={Sample(k+11),Sample(k+12),Sample(k+13),Sample(k+14)};
        SaveRig(f,x);
    }
    static void EmitRotation(Quaternionf q) { for (float v:{q.w,q.x,q.y,q.z}) Emit(Bits(v)); }
    static void Values(const Thrust& x) {
        Emit(x.mBone);
        Emit(x.mUnknownA8);
        for (float v:{x.mMinimum.x,x.mMinimum.y,x.mMinimum.z,x.mMaximum.x,x.mMaximum.y,x.mMaximum.z,
                      x.mTurnForceMult,x.mTurnSpeed,x.mForward.x,x.mForward.y,x.mForward.z}) Emit(Bits(v));
        EmitRotation(x.mCurrent);
    }
    void Load(FILE* f) {
        Thrust x;
        LoadRig(f,x);
        Check(x.mUnit.Get()==(k&1 ? &unit:nullptr) && x.mLabel=="Thruster");
        Values(x);
    }
    void Create() {
        bp.mAir.mCanFly=k&2;
        unit.mConstant.mBlueprint=&bp;
        unit.mUnitMotion=&motion;
        unit.mVariable.mTransform28.position={.25f,1,1.5f};
        CreateRig(setup);
        Check(m->mUnit.Get()==&unit && m->mLabel==(k&1 ? "Long thruster label":"Thruster"));
        Values(*m);
    }
    void Tick(U j) {
        if (auto* action=Action(j)) Run(action);
        Frame d(k,j);
        motion.mVelocity={d.vx,d.vy,d.vz};
        motion.mRequestedForce={d.fx,d.fy,d.fz};
        motion.mAngularMomentum.y=d.yaw;
        unit.mVariable.mUnknown115=j==13;
        m->Update();
        Values(*m);
        auto& b=*unit.mActor->mPose->Bone(m->mBones[0].index);
        Emit(b.mFlags);
        EmitRotation(b.mLocal.rotation);
    }
    void Finish() {
        NativeRig::Finish();
        unit.mConstant.mBlueprint=nullptr;
        unit.mUnitMotion=nullptr;
    }
};
} // namespace maniptest

int main(int argc,char** argv) {
    return maniptest::Cases<maniptest::Native>(argc,argv,"thrustlua64.tmp");
}

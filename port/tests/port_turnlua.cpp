#include "../src/moho/TurnManipulator.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitMotion.h"
#include "manip_native.h"
#include "turnlua_fixture.h"

namespace maniptest {
using Turn=CTurnManipulator;
struct Native final : NativeRig<Turn,TurnLuaBindings> {
    using NativeRig::NativeRig;
    struct Agent final : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    CUnitMotion motion{unit};
    void Save(FILE* f) {
        Turn x;
        x.mUnit.Set(k&1 ? &unit:nullptr);
        x.mBone=int(k)-2;
        x.mTurnSpeed=Sample(k);
        x.mAngle=Sample(k+1);
        x.mInvert=k&2;
        x.mMinimum={Sample(k+2),Sample(k+3),Sample(k+4)};
        x.mMaximum={Sample(k+5),Sample(k+6),Sample(k+7)};
        x.mCurrent={Sample(k+8),Sample(k+9),Sample(k+10),Sample(k+11)};
        SaveRig(f,x);
    }
    static void EmitRotation(Quaternionf q) { for (float v:{q.w,q.x,q.y,q.z}) Emit(Bits(v)); }
    static void Values(const Turn& x) {
        Emit(x.mBone);Emit(Bits(x.mTurnSpeed));Emit(Bits(x.mAngle));Emit(x.mInvert);
        for (float v:{x.mMinimum.x,x.mMinimum.y,x.mMinimum.z,x.mMaximum.x,x.mMaximum.y,x.mMaximum.z})
            Emit(Bits(v));
        EmitRotation(x.mCurrent);
    }
    void Load(FILE* f) {
        Turn x;
        LoadRig(f,x);
        Check(x.mUnit.Get()==(k&1 ? &unit:nullptr));
        Values(x);
    }
    void Create() {
        unit.mUnitMotion=&motion;
        unit.mVariable.mTransform28.position={.25f,1,1.5f};
        CreateRig(setup);
        Check(m->mUnit.Get()==&unit);
        Values(*m);
    }
    void Tick(U j) {
        if (auto* action=Action(j)) Run(action);
        Frame d(k,j);
        motion.mDestination={d.x,d.y,d.z};
        agent.mFacingX=d.fx;agent.mFacingZ=d.fz;
        unit.mVariable.mTransform28.rotation={d.w,d.qx,d.qy,d.qz};
        unit.mNavigationAgent=d.agent ? &agent:nullptr;
        unit.mVariable.mUnknown115=j==13;
        if (j==17) m->mBone=-1;
        if (j==18) m->mBone=m->mBones[0].index;
        m->Update();
        Values(*m);
        auto& b=*unit.mActor->mPose->Bone(m->mBones[0].index);
        Emit(b.mFlags);
        EmitRotation(b.mLocal.rotation);
    }
    void Finish() {
        NativeRig::Finish();
        unit.mNavigationAgent=nullptr;
        unit.mUnitMotion=nullptr;
    }
};
} // namespace maniptest

int main(int argc,char** argv) {
    return maniptest::Cases<maniptest::Native>(argc,argv,"turnlua64.tmp");
}

#include "../src/moho/SlaveManipulator.h"
#include "manip_native.h"
#include "slavelua_fixture.h"

namespace maniptest {
using Slave=CSlaveManipulator;
struct Native final : NativeRig<Slave,SlaveLuaBindings> {
    using NativeRig::NativeRig;
    void Save(FILE* f) {
        Matrix3 a{},b{};
        Matrices(k,a,b);
        Show(Slave::RelativeAxes(a,b));
        Slave x;
        Check(!x.mSource && x.mCurrent.w==1 && !x.mCurrent.x && !x.mCurrent.y &&
              !x.mCurrent.z && !x.mMaxRate);
        x.mSource=int(k)-2;
        x.mCurrent={Value(k),Value(k+1),Value(k+2),Value(k+3)};
        x.mMaxRate=Value(k+4);
        SaveRig(f,x);
    }
    void Load(FILE* f) {
        Slave x;
        LoadRig(f,x);
        Check(x.mSource==int(k)-2 && x.mCurrent.w==Value(k) && x.mCurrent.x==Value(k+1) &&
              x.mCurrent.y==Value(k+2) && x.mCurrent.z==Value(k+3) && x.mMaxRate==Value(k+4));
    }
    void Create() {
        unit.mActor->mPrevious=std::make_shared<CAniPose>(1,unit.mVariable.mScmResource);
        CreateRig(setup);
        Emit(m->mSource);Emit(m->mBones[0].index);Emit(Bits(m->mMaxRate));
    }
    static void ShowRotation(const Quaternionf& q) {
        for (float v:{q.w,q.x,q.y,q.z}) Emit(Bits(v));
    }
    void Tick(U j) {
        if (auto* action=Action(j)) Run(action);
        auto& first=m->mBones[0];
        if (j==7) first.flags&=0x7fff;
        if (j==9) first.flags|=0x8000;
        auto* source=unit.mActor->mPrevious->Bone(m->mSource);
        std::memcpy(&source->mLocal.rotation,Frame(k,j),16);
        m->Update();
        Emit(m->mSet);
        ShowRotation(m->mCurrent);Emit(Bits(m->mMaxRate));
        auto& b=*unit.mActor->mPose->Bone(first.index);
        Emit(b.mFlags);
        ShowRotation(b.mLocal.rotation);ShowRotation(b.mOffset.rotation);
    }
};
} // namespace maniptest
int main(int argc,char** argv) {
    return maniptest::Cases<maniptest::Native>(argc,argv,"slavelua64.tmp");
}

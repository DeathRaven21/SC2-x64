#include "AniManipulatorReflect.h"
#include "BuilderArm.h"
#include "RWeakPtrType.h"
#include "SimReflect.h"
#include "Unit.h"
#include "AniManipulatorFields.h"

namespace Moho {
namespace {
using namespace gpg;
using Bindings=fastvector<SAniManipBinding>;

using namespace ani_fields;

// The actor owns the ring. The link here is a back reference, and the
// simulation is registered by the caller before loading the graph.
void LoadManipulator(ReadArchive* a,void* object,int,RRef*) {                 // 0x716060
    auto& m=*static_cast<IAniManipulator*>(object);
    Field<CScriptEvent>(*a,m);
    a->ReadBool(&m.mEnabled);
    RRef owner{};
    m.mController=RWeakPtrType<CAniActor>::ReadTarget(a,&owner);
    owner={};
    ReadSim(*a,m.mSim,&owner);
    a->ReadInt(&m.mPriority);
    Field<Bindings>(*a,m.mBones);
}
void SaveManipulator(WriteArchive* a,void* object,int,RRef*) {                // 0x716130
    auto& m=*static_cast<IAniManipulator*>(object);
    Field<CScriptEvent>(*a,m);
    a->WriteBool(m.mEnabled);
    RRef owner{};
    a->WritePointer(REF_MakeDynamic(m.mController),kTrackUnowned,&owner);
    owner={};
    WriteSim(*a,m.mSim,&owner);
    a->WriteInt(m.mPriority);
    Field<Bindings>(*a,m.mBones);
}

template<class A> void Arm(A* a,void* object,int,RRef*) {                     // 0x70e6d0, 0x70e800
    auto& m=*static_cast<CBuilderArmManipulator*>(object);
    Field<IAniManipulator>(*a,m);
    Field<WeakPtr<Unit>>(*a,m.mUnit);
    Value(*a,m.mYaw);
    Value(*a,m.mPitch);
    Value(*a,m.mAimBone);
    Value(*a,m.mTracking);
    Value(*a,m.mYawCenter);
    Value(*a,m.mYawRange);
    Value(*a,m.mYawStep);
    Value(*a,m.mPitchCenter);
    Value(*a,m.mPitchRange);
    Value(*a,m.mPitchStep);
    Value(*a,m.mReady);
}
} // namespace

void ANIMANIP_RegisterReflection() {
    Unit::RegisterReflection();
    SIM_RegisterReflection();
    ANIBINDING_RegisterReflection();
    static SerSaveLoadHelper<IAniManipulator> base(LoadManipulator,SaveManipulator);
    static SerSaveLoadHelper<CBuilderArmManipulator> arm(Arm<ReadArchive>,Arm<WriteArchive>);
}
} // namespace Moho

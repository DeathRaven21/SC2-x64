#include "BuildTaskReflect.h"
#include "BlueprintType.h"
#include "BuildTaskArchive.h"
#include "CommandBuild.h"
#include "CommandMobileBuild.h"
#include "CommandRepair.h"
#include "CommandUpgrade.h"
#include "FactoryBuild.h"
#include "MathReflect.h"
#include "RWeakPtrType.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
namespace {
using namespace gpg;

template<class T>
void Describe(BlueprintType<T>& type) {
    type.Defaults();
    type.template Base<CCommandTask>();
    if constexpr (std::is_base_of_v<Listener<ECommandEvent>,T>) {
        T sample;
        auto* listener=static_cast<Listener<ECommandEvent>*>(&sample);
        auto* base=RTYPE_Of<Listener<ECommandEvent>>();
        int offset=int(std::uintptr_t(listener)-std::uintptr_t(&sample));
        type.AddBase({base->GetName(),base,offset});
    }
}

// The command and blueprint pointers are non-owning references. Only the
// weak targets join intrusive lists. Event subscriptions are restored by
// the corresponding broadcaster, independently of these fields.
template<class T>
void Load(ReadArchive* a,void* p,int,RRef*) {
    auto& t=*static_cast<T*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&t),&owner);
    auto weak=[&](ScopedWeakPtr<Unit>& u) {
        a->Read(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&u),&owner);
    };
    if constexpr (std::is_same_v<T,CUnitMobileBuildTask>) {                   // 0x6c90a0
        a->Read(RTYPE_Of<CBuildTaskHelper>(),&t.mBuild,&owner);
        t.mCommand=RWeakPtrType<CUnitCommand>::ReadTarget(a,&owner);
        t.mBlueprint=RWeakPtrType<RUnitBlueprint>::ReadTarget(a,&owner);
        a->Read(RTYPE_Of<Vector3>(),&t.mPosition,&owner);
        a->Read(RTYPE_Of<Quaternionf>(),&t.mOrientation,&owner);
        a->Read(RTYPE_Of<Vector3>(),&t.mRallyOffset,&owner);
        a->ReadInt(&t.mBlocked);
        weak(t.mTarget);
        a->Read(RTYPE_Of<WeakPtr<Entity>>(),static_cast<WeakPtr<Entity>*>(&t.mWreck),&owner);
        a->Read(RTYPE_Of<Rect2i>(),&t.mArea,&owner);
        a->Read(RTYPE_Of<Rect2f>(),&t.mSkirt,&owner);
        a->ReadInt(&t.mRetries);
    } else if constexpr (std::is_same_v<T,CUnitUpgradeTask>) {                // 0x6c9570
        t.mBlueprint=RWeakPtrType<RUnitBlueprint>::ReadTarget(a,&owner);
        a->Read(RTYPE_Of<CBuildTaskHelper>(),&t.mBuild,&owner);
        weak(t.mReplacement);
    } else if constexpr (std::is_same_v<T,CUnitRepairTask>) {                 // 0x6c9730
        a->Read(RTYPE_Of<CRepairTaskHelper>(),&t.mRepair,&owner);
        t.mCommand=RWeakPtrType<CUnitCommand>::ReadTarget(a,&owner);
        weak(t.mTarget);
        weak(t.mActive);
        weak(t.mFocus);
        a->ReadUInt(&t.mGuardCount);
        a->ReadBool(&t.mStationary);
        a->ReadBool(&t.mAssisting);
    } else {                                                                 // 0x6c9a00
        ReadCommandTaskPointer(*a,t.mParent,&owner);
        t.mBlueprint=RWeakPtrType<RUnitBlueprint>::ReadTarget(a,&owner);
        a->Read(RTYPE_Of<CBuildTaskHelper>(),&t.mBuild,&owner);
        weak(t.mAssistFactory);
        a->ReadInt(&t.mUnknown80);
        a->ReadBool(&t.mHadCommand);
        a->Read(RTYPE_Of<WeakPtr<CUnitCommand>>(),static_cast<WeakPtr<CUnitCommand>*>(&t.mCommand),&owner);
    }
}

template<class T>
void Save(WriteArchive* a,void* p,int,RRef*) {
    auto& t=*static_cast<T*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&t),&owner);
    auto weak=[&](ScopedWeakPtr<Unit>& u) {
        a->Write(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&u),&owner);
    };
    if constexpr (std::is_same_v<T,CUnitMobileBuildTask>) {                   // 0x6c92e0
        a->Write(RTYPE_Of<CBuildTaskHelper>(),&t.mBuild,&owner);
        RWeakPtrType<CUnitCommand>::WriteTarget(a,t.mCommand,&owner);
        RWeakPtrType<RUnitBlueprint>::WriteTarget(a,t.mBlueprint,&owner);
        a->Write(RTYPE_Of<Vector3>(),&t.mPosition,&owner);
        a->Write(RTYPE_Of<Quaternionf>(),&t.mOrientation,&owner);
        a->Write(RTYPE_Of<Vector3>(),&t.mRallyOffset,&owner);
        a->WriteInt(t.mBlocked);
        weak(t.mTarget);
        a->Write(RTYPE_Of<WeakPtr<Entity>>(),static_cast<WeakPtr<Entity>*>(&t.mWreck),&owner);
        a->Write(RTYPE_Of<Rect2i>(),&t.mArea,&owner);
        a->Write(RTYPE_Of<Rect2f>(),&t.mSkirt,&owner);
        a->WriteInt(t.mRetries);
    } else if constexpr (std::is_same_v<T,CUnitUpgradeTask>) {                // 0x6c9640
        RWeakPtrType<RUnitBlueprint>::WriteTarget(a,t.mBlueprint,&owner);
        a->Write(RTYPE_Of<CBuildTaskHelper>(),&t.mBuild,&owner);
        weak(t.mReplacement);
    } else if constexpr (std::is_same_v<T,CUnitRepairTask>) {                 // 0x6c9880
        a->Write(RTYPE_Of<CRepairTaskHelper>(),&t.mRepair,&owner);
        RWeakPtrType<CUnitCommand>::WriteTarget(a,t.mCommand,&owner);
        weak(t.mTarget);
        weak(t.mActive);
        weak(t.mFocus);
        a->WriteUInt(t.mGuardCount);
        a->WriteBool(t.mStationary);
        a->WriteBool(t.mAssisting);
    } else {                                                                 // 0x6c9b30
        WriteCommandTaskPointer(*a,t.mParent,&owner);
        RWeakPtrType<RUnitBlueprint>::WriteTarget(a,t.mBlueprint,&owner);
        a->Write(RTYPE_Of<CBuildTaskHelper>(),&t.mBuild,&owner);
        weak(t.mAssistFactory);
        a->WriteInt(t.mUnknown80);
        a->WriteBool(t.mHadCommand);
        a->Write(RTYPE_Of<WeakPtr<CUnitCommand>>(),static_cast<WeakPtr<CUnitCommand>*>(&t.mCommand),&owner);
    }
}

template<class T>
void Register(const char* name,const char* descriptor) {
    static BlueprintType<T> type(name,descriptor,Describe<T>);
    static SerSaveLoadHelper<T> fields(Load<T>,Save<T>);
}
} // namespace

void COMMAND_RegisterConstructionTasks() {
    COMMAND_RegisterBuildTasks();
    COMMAND_RegisterBuildHelpers();
    CUnitCommand::RegisterReflection();
    UNIT_RegisterBlueprintReflection();
    MATH_RegisterReflection();
    TRANSFORM_RegisterReflection();
    Register<CUnitMobileBuildTask>("CUnitMobileBuildTask",".?AVCUnitMobileBuildTask@Moho@@");
    Register<CUnitUpgradeTask>("CUnitUpgradeTask",".?AVCUnitUpgradeTask@Moho@@");
    Register<CUnitRepairTask>("CUnitRepairTask",".?AVCUnitRepairTask@Moho@@");
    Register<CFactoryBuildTask>("CFactoryBuildTask",".?AVCFactoryBuildTask@Moho@@");
}
} // namespace Moho

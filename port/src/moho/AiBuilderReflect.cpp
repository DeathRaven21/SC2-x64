#include "AiBuilderReflect.h"
#include "AiBuilder.h"
#include "BlueprintType.h"
#include "BuilderArm.h"
#include "AniActorReflect.h"
#include "RWeakPtrType.h"
#include "Unit.h"

namespace Moho {
namespace {
using namespace gpg;

void ConstructBuilder(ReadArchive*,int,RRef*,SerConstructResult* out) {       // 0x6585b0,0x6585c0
    out->SetUnowned(REF_MakeDynamic(new CAiBuilderImpl),0);
}
void DeleteBuilder(void* object) { delete static_cast<CAiBuilderImpl*>(object); } // 0x65d070

template<class T> void Field(ReadArchive& a,T& value) {
    RRef owner{};
    a.Read(RTYPE_Of<T>(),&value,&owner);
}
template<class T> void Field(WriteArchive& a,T& value) {
    RRef owner{};
    a.Write(RTYPE_Of<T>(),&value,&owner);
}
void Flag(ReadArchive& a,bool& value) { a.ReadBool(&value); }
void Flag(WriteArchive& a,bool& value) { a.WriteBool(value); }
void RegisterStage(ReadArchive& a,CTaskStage& stage) { a.PreRegister(REF_Make(&stage)); }
void RegisterStage(WriteArchive& a,CTaskStage& stage) { a.PreRegisterOwned(REF_Make(&stage)); }

template<class T> void Pointer(ReadArchive& a,T*& value) {
    RRef owner{};
    value=RWeakPtrType<T>::ReadTarget(&a,&owner);
}
template<class T> void Pointer(WriteArchive& a,T*& value) {
    RRef owner{};
    a.WritePointer(REF_MakeDynamic(value),kTrackUnowned,&owner);
}

// 0x6587c0. The repair task can already exist through a thread in the local
// stage. Promote that reference to owned at the point the vector receives it.
// The second vector is a series of existing arm links, without a promotion.
void Links(ReadArchive& a,CAiBuilderImpl& builder) {
    unsigned count{};
    a.ReadUInt(&count);
    builder.mRepairTasks.resize(count);
    for (auto*& task:builder.mRepairTasks) {                                  // 0x65d150
        RRef owner{};
        auto* tracked=a.ReadPointer(&owner);
        task=nullptr;
        if (tracked->mObj) {
            auto ref=REF_UpcastStatic({tracked->mObj,tracked->mType},RTYPE_Of<CAcquireRepairTargetTask>());
            task=static_cast<CAcquireRepairTargetTask*>(ref.mObj);
            tracked->mState=kTrackOwned;
        }
    }
    a.ReadUInt(&count);
    builder.mArms.resize(count);
    for (auto& link:builder.mArms) {
        CBuilderArmManipulator* arm=nullptr;
        Pointer(a,arm);
        link.Set(arm);
    }
}
void Links(WriteArchive& a,CAiBuilderImpl& builder) {                          // 0x6586f0
    a.WriteUInt(unsigned(builder.mRepairTasks.size()));
    for (auto* task:builder.mRepairTasks) {
        RRef owner{};
        a.WritePointer(REF_MakeDynamic(task),kTrackOwned,&owner);
    }
    a.WriteUInt(unsigned(builder.mArms.size()));
    for (auto& link:builder.mArms) {
        auto* arm=link.Get();
        Pointer(a,arm);
    }
}

template<class A> void Builder(A* a,void* object,int,RRef*) {                 // 0x65e560,0x65e6e0
    auto& b=*static_cast<CAiBuilderImpl*>(object);
    RegisterStage(*a,b.mStage);
    Pointer(*a,b.mUnit);
    Flag(*a,b.mEnabled);
    Flag(*a,b.mArmReady);
    Field(*a,b.mBuildPosition);
    Field(*a,b.mSites.mEntries);
    Field(*a,b.mCommands);
    Field(*a,b.mStage);
    Field(*a,static_cast<WeakPtr<CTaskThread>&>(b.mThread));
    Links(*a,b);
    if constexpr (std::is_same_v<A,ReadArchive>) b.mDirty=true;
}

template<class A> void Driver(A* a,void* object,int,RRef*) {                  // 0x658c50,0x658c80
    // The driver emits just one pointer. Unlike the repair task it omits
    // the CTask object record. CTaskThread restores the stack linkage.
    Pointer(*a,static_cast<LAiBuilderImpl*>(object)->mBuilder);
}
template<class A> void Repair(A* a,void* object,int,RRef*) {                  // 0x65e920,0x65e9b0
    auto& t=*static_cast<CAcquireRepairTargetTask*>(object);
    Field(*a,static_cast<CTask&>(t));
    Pointer(*a,t.mUnit);
    Pointer(*a,t.mBuilder);
    Flag(*a,t.mReclaiming);
}
} // namespace

void BUILDER_RegisterReflection() {
    Unit::RegisterReflection();
    BUILDER_RegisterSites();
    COMMAND_RegisterList();
    ANIACTOR_RegisterReflection();
    static BlueprintType<IAiBuilder> base("IAiBuilder",".?AVIAiBuilder@Moho@@",nullptr);
    static BlueprintType<CAiBuilderImpl> builder("CAiBuilderImpl",".?AVCAiBuilderImpl@Moho@@",
        [](auto& t){t.template Base<IAiBuilder>();});
    static SerConstructHelper<CAiBuilderImpl> create(ConstructBuilder,DeleteBuilder);
    static SerSaveLoadHelper<CAiBuilderImpl> data(Builder<ReadArchive>,Builder<WriteArchive>);
    static BlueprintType<LAiBuilderImpl> driver("LAiBuilderImpl",".?AVLAiBuilderImpl@Moho@@",
        [](auto& t){t.Defaults();t.template Base<CTask>();});
    static SerSaveLoadHelper<LAiBuilderImpl> link(Driver<ReadArchive>,Driver<WriteArchive>);
    static BlueprintType<CAcquireRepairTargetTask> repair("CAcquireRepairTargetTask",
        ".?AVCAcquireRepairTargetTask@Moho@@",[](auto& t){t.Defaults();t.template Base<CTask>();});
    static SerSaveLoadHelper<CAcquireRepairTargetTask> task(Repair<ReadArchive>,Repair<WriteArchive>);
}
} // namespace Moho

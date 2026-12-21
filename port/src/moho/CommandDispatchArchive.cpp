#include "CommandDispatchArchive.h"
#include "CommandDispatchImpl.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "RWeakPtrType.h"

namespace Moho {
namespace {
using namespace gpg;
using Normal=IAiCommandDispatchImpl;
using Immediate=IAiCommandILDispatchImpl;

template<class T,class Base> void AddOffset(BlueprintType<T>& t,T& sample) {
    auto* base=RTYPE_Of<Base>();
    auto offset=std::uintptr_t(static_cast<Base*>(&sample))-std::uintptr_t(&sample);
    t.AddBase({base->GetName(),base,int(offset)});
}

void DescribeNormal(BlueprintType<Normal>& t) {                                // 0x6524c0
    Normal sample;
    t.Base<CCommandTask>();                                                   // 0x655930
    AddOffset<Normal,IAiCommandDispatch>(t,sample);                            // 0x655990
    AddOffset<Normal,Listener<EUnitCommandQueueStatus>>(t,sample);            // 0x6559f0
}

void DescribeImmediate(BlueprintType<Immediate>& t) {                          // 0x652fb0
    Immediate sample;
    t.Base<CCommandTask>();                                                   // 0x655ad0
    AddOffset<Immediate,IAiCommandILDispatch>(t,sample);                       // 0x655b30
}

template<class T> void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {
    result->SetUnowned(REF_MakeDynamic(new T),0);                             // 0x652660, 0x653130
}

void LoadNormal(ReadArchive* a,void* p,int,RRef*) {                           // 0x656a90
    auto& d=*static_cast<Normal*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&d),&owner);
    a->ReadBool(&d.mIssued);
    a->ReadBool(&d.mIdle);
    d.mQueue=RWeakPtrType<CUnitCommandQueue>::ReadTarget(a,&owner);
    // The queue's own broadcaster restores the subscription.
}

void SaveNormal(WriteArchive* a,void* p,int,RRef*) {                          // 0x656b10
    auto& d=*static_cast<Normal*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&d),&owner);
    a->WriteBool(d.mIssued);
    a->WriteBool(d.mIdle);
    RWeakPtrType<CUnitCommandQueue>::WriteTarget(a,d.mQueue,&owner);
}

void LoadImmediate(ReadArchive* a,void* p,int,RRef*) {                        // 0x656bb0
    auto& d=*static_cast<Immediate*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&d),&owner);
    d.mQueue=RWeakPtrType<CUnitCommandIL>::ReadTarget(a,&owner);
    auto* stage=a->ReadPointer(&owner);                                       // 0x63cc20
    CTaskStage* value=nullptr;
    if (stage->mObj) {
        auto ref=REF_UpcastStatic({stage->mObj,stage->mType},RTYPE_Of<CTaskStage>());
        value=static_cast<CTaskStage*>(ref.mObj);
        stage->mState=kTrackOwned;
    }
    d.mStage.reset(value);
    LoadDispatchTasks(*a,d.mTasks);
}

void SaveImmediate(WriteArchive* a,void* p,int,RRef*) {                       // 0x656c50
    auto& d=*static_cast<Immediate*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&d),&owner);
    RWeakPtrType<CUnitCommandIL>::WriteTarget(a,d.mQueue,&owner);
    a->WritePointer(REF_Make(d.mStage.get()),kTrackOwned,&owner);
    SaveDispatchTasks(*a,d.mTasks);
}
} // namespace

void COMMAND_RegisterDispatchers() {
    COMMAND_RegisterBuildTasks();
    COMMAND_RegisterQueues();
    DISPATCH_RegisterMap();
    static BlueprintType<IAiCommandDispatch> base(
        "IAiCommandDispatch",".?AVIAiCommandDispatch@Moho@@",nullptr);
    static BlueprintType<Normal> normal(
        "IAiCommandDispatchImpl",".?AVIAiCommandDispatchImpl@Moho@@",DescribeNormal);
    static SerConstructHelper<Normal> construct(Construct<Normal>,
        [](void* p) { delete static_cast<Normal*>(p); });
    static SerSaveLoadHelper<Normal> fields(LoadNormal,SaveNormal);
    static BlueprintType<IAiCommandILDispatch> ilBase(
        "IAiCommandILDispatch",".?AVIAiCommandILDispatch@Moho@@",nullptr);
    static BlueprintType<Immediate> immediate(
        "IAiCommandILDispatchImpl",".?AVIAiCommandILDispatchImpl@Moho@@",DescribeImmediate);
    static SerConstructHelper<Immediate> makeImmediate(Construct<Immediate>,
        [](void* p) { delete static_cast<Immediate*>(p); });
    static SerSaveLoadHelper<Immediate> ilFields(LoadImmediate,SaveImmediate);
}
} // namespace Moho

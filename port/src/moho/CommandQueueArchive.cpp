#include "CommandQueue.h"
#include "BlueprintType.h"
#include "RWeakPtrType.h"
#include "SerializedEnum.h"
#include "Unit.h"

namespace Moho {
namespace {
using namespace gpg;
using Channel=Broadcaster<EUnitCommandQueueStatus>;

// Only the unit pointer is in the constructor arguments. The ordinary
// serializer still transfers the fields after the new object is tracked.
template<class T> void SaveOwner(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* out) {
    RRef owner{};
    RWeakPtrType<Unit>::WriteTarget(a,static_cast<T*>(p)->mUnit,&owner);
    out->mState=kTrackUnowned;                                                 // 0x7f9c90, 0x7fbd30
}
template<class T> void LoadOwner(ReadArchive* a,int,RRef*,SerConstructResult* out) {
    RRef owner{};
    auto* unit=RWeakPtrType<Unit>::ReadTarget(a,&owner);
    out->SetUnowned(REF_Make(new T(unit)),0);                                  // 0x7f9e50, 0x7fbf20
}
template<class T> void RegisterOwner() {
    static SerSaveConstructHelper<T> save(SaveOwner<T>);
    static SerConstructHelper<T> load(LoadOwner<T>,[](void* p){ delete static_cast<T*>(p); });
}

template<class T> void ReadValue(ReadArchive& a,T& item) {
    RRef owner{};
    a.Read(RTYPE_Of<T>(),&item,&owner);
}
template<class T> void WriteValue(WriteArchive& a,T& item) {
    RRef owner{};
    a.Write(RTYPE_Of<T>(),&item,&owner);
}

void ReadIL(ReadArchive* a,void* p,int,RRef*) {                                // 0x7f9b70
    ReadValue(*a,static_cast<CUnitCommandIL*>(p)->mCommands);
}
void WriteIL(WriteArchive* a,void* p,int,RRef*) {                              // 0x7f9bc0
    WriteValue(*a,static_cast<CUnitCommandIL*>(p)->mCommands);
}

void DescribeQueue(BlueprintType<CUnitCommandQueue>& t) {
    t.Base<Channel>();                                                         // 0x805f80
}
void ReadQueue(ReadArchive* a,void* p,int,RRef*) {                             // 0x806780
    auto& q=*static_cast<CUnitCommandQueue*>(p);
    ReadValue(*a,static_cast<Channel&>(q));
    ReadValue(*a,q.mCommands);
    ReadValue(*a,q.mType);
    a->ReadUInt(&q.mUnknown24);
    ReadValue(*a,q.mLastType);
    q.mDirty=true;
}
void WriteQueue(WriteArchive* a,void* p,int,RRef*) {                           // 0x806870
    auto& q=*static_cast<CUnitCommandQueue*>(p);
    WriteValue(*a,static_cast<Channel&>(q));
    WriteValue(*a,q.mCommands);
    WriteValue(*a,q.mType);
    a->WriteUInt(q.mUnknown24);
    WriteValue(*a,q.mLastType);
}
} // namespace

void COMMAND_RegisterQueues() {
    COMMAND_RegisterList();
    Unit::RegisterReflection();
    UNITCOMMAND_RegisterEnums();
    static detail::SerializedEnumInfo status(typeid(EUnitCommandQueueStatus),
        "EUnitCommandQueueStatus",".?AW4EUnitCommandQueueStatus@Moho@@",nullptr,nullptr,0);
    RegisterBroadcaster<EUnitCommandQueueStatus>(
        ".?AV?$Broadcaster@W4EUnitCommandQueueStatus@Moho@@@Moho@@",
        ".?AV?$Listener@W4EUnitCommandQueueStatus@Moho@@@Moho@@");
    static BlueprintType<CUnitCommandIL> il("CUnitCommandIL",".?AVCUnitCommandIL@Moho@@",nullptr);
    static SerSaveLoadHelper<CUnitCommandIL> ilFields(ReadIL,WriteIL);
    RegisterOwner<CUnitCommandIL>();
    static BlueprintType<CUnitCommandQueue> queue(
        "CUnitCommandQueue",".?AVCUnitCommandQueue@Moho@@",DescribeQueue);
    RegisterOwner<CUnitCommandQueue>();
    static SerSaveLoadHelper<CUnitCommandQueue> fields(ReadQueue,WriteQueue);
}
} // namespace Moho

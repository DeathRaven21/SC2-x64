#include "AttackerTaskReflect.h"
#include "AiAttackerImpl.h"
#include "AttackerTypes.h"
#include "BlueprintType.h"
#include "CommandActionReflect.h"
#include "RWeakPtrType.h"
#include "SerializedEnum.h"
#include "Unit.h"
#include "gpg/RVectorType.h"

namespace Moho {
using namespace gpg;

CAiAttackerImpl* ReadConcreteAttacker(ReadArchive& a,RRef* owner) {            // 0x6a0600
    auto* p=a.ReadPointer(owner);
    if (!p->mObj) return nullptr;
    auto ref=REF_UpcastStatic({p->mObj,p->mType},RTYPE_Of<CAiAttackerImpl>());
    return static_cast<CAiAttackerImpl*>(ref.mObj);
}
void WriteConcreteAttacker(WriteArchive& a,CAiAttackerImpl* obj,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(obj),kTrackUnowned,owner);                   // 0x69e600
}

ReadArchive& ReadOwnedAcquisition(ReadArchive& a,CAcquireTargetTask*& out,RRef* owner) { // 0x69d1b0
    auto* info=a.ReadPointer(owner);
    if (info->mObj) {
        auto ref=REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<CAcquireTargetTask>());
        out=static_cast<CAcquireTargetTask*>(ref.mObj);
        info->mState=kTrackOwned;
    } else out=nullptr;
    return a;
}
WriteArchive& WriteOwnedAcquisition(WriteArchive& a,CAcquireTargetTask* task,RRef* owner) { // 0x69d110
    a.WritePointer(REF_MakeDynamic(task),kTrackOwned,owner);
    return a;
}

namespace {
constexpr REnumValue beamEvents[]={
    {0,"COLLISIONBEAMEVENT_HitTarget"},
    {1,"COLLISIONBEAMEVENT_MissTarget"},
    {2,"COLLISIONBEAMEVENT_Irrelevant"}
};

// Unlike a Broadcaster, each projectile or beam keeps one weak listener.
// Both listener bases may refer to one acquisition task at different offsets.
template<class Event>
void RegisterChannel(const char* channelName,const char* channelDesc,
                     const char* listenerName,const char* listenerDesc) {
    using Channel=ManyToOneBroadcaster<Event>;
    using Recipient=ManyToOneListener<Event>;
    static BlueprintType<Recipient> listener(listenerName,listenerDesc,nullptr);
    static BlueprintType<Channel> channel(channelName,channelDesc,[](auto& t) {
        t.mVersion=1;
        t.mSerLoad=[](ReadArchive* a,void* p,int,RRef* owner) {
            static_cast<Channel*>(p)->Set(RWeakPtrType<Recipient>::ReadTarget(a,owner));
        };
        t.mSerSave=[](WriteArchive* a,void* p,int,RRef* owner) {
            RWeakPtrType<Recipient>::WriteTarget(a,static_cast<Channel*>(p)->Get(),owner);
        };
    });
}

// The stage writes thread membership. The driver records just its owner,
// whereas the acquisition task writes the CTask base and three references.
void LoadDriver(ReadArchive* a,void* p,int,RRef*) {                           // 0x6933b0
    RRef owner{};
    static_cast<LAiAttackerImpl*>(p)->mAttacker=ReadConcreteAttacker(*a,&owner);
}
void SaveDriver(WriteArchive* a,void* p,int,RRef*) {                          // 0x6933e0
    RRef owner{};
    WriteConcreteAttacker(*a,static_cast<LAiAttackerImpl*>(p)->mAttacker,&owner);
}

template<class Event> void ListenerBase(BlueprintType<CAcquireTargetTask>& type,CAcquireTargetTask& task) {
    using Recipient=ManyToOneListener<Event>;
    auto* t=RTYPE_Of<Recipient>();
    auto* base=static_cast<Recipient*>(&task);
    int offset=int(reinterpret_cast<std::uintptr_t>(base)-reinterpret_cast<std::uintptr_t>(&task));
    type.AddBase({t->GetName(),t,offset});
}
void DescribeTask(BlueprintType<CAcquireTargetTask>& type) {                  // 0x696520
    type.Defaults();
    type.Base<CTask>();
    CAcquireTargetTask sample;
    ListenerBase<EProjectileImpactEvent>(type,sample);                         // 0x69d280
    ListenerBase<ECollisionBeamEvent>(type,sample);                            // 0x69d2e0
}
void LoadTask(ReadArchive* a,void* p,int,RRef*) {                             // 0x69faa0
    auto& task=*static_cast<CAcquireTargetTask*>(p);
    RRef base{},weapon{},owner{},unit{};
    a->Read(RTYPE_Of<CTask>(),static_cast<CTask*>(&task),&base);
    ReadUnitWeapon(*a,task.mWeapon,&weapon);
    task.mAttacker=ReadConcreteAttacker(*a,&owner);
    task.mUnit=RWeakPtrType<Unit>::ReadTarget(a,&unit);
}
void SaveTask(WriteArchive* a,void* p,int,RRef*) {                            // 0x69fb30
    auto& task=*static_cast<CAcquireTargetTask*>(p);
    RRef base{},weapon{},owner{},unit{};
    a->Write(RTYPE_Of<CTask>(),static_cast<CTask*>(&task),&base);
    WriteUnitWeapon(*a,task.mWeapon,&weapon);
    WriteConcreteAttacker(*a,task.mAttacker,&owner);
    RWeakPtrType<Unit>::WriteTarget(a,task.mUnit,&unit);
}
} // namespace

void ATTACKER_RegisterTasks() {
    ATTACKER_RegisterTypes();
    Unit::RegisterReflection();
    UnitWeapon::RegisterReflection();
    CProjectileAttributes::RegisterReflection();
    static detail::SerializedEnumInfo beam(typeid(ECollisionBeamEvent),"ECollisionBeamEvent",
        ".?AW4ECollisionBeamEvent@Moho@@","COLLISIONBEAMEVENT_",beamEvents,3);
    RegisterChannel<ECollisionBeamEvent>(
        "ManyToOneBroadcaster<ECollisionBeamEvent>",".?AV?$ManyToOneBroadcaster@W4ECollisionBeamEvent@Moho@@@Moho@@",
        "ManyToOneListener<ECollisionBeamEvent>",".?AV?$ManyToOneListener@W4ECollisionBeamEvent@Moho@@@Moho@@");
    RegisterChannel<EProjectileImpactEvent>(
        "ManyToOneBroadcaster<EProjectileImpactEvent>",".?AV?$ManyToOneBroadcaster@W4EProjectileImpactEvent@Moho@@@Moho@@",
        "ManyToOneListener<EProjectileImpactEvent>",".?AV?$ManyToOneListener@W4EProjectileImpactEvent@Moho@@@Moho@@");
    static BlueprintType<LAiAttackerImpl> driver("LAiAttackerImpl",".?AVLAiAttackerImpl@Moho@@",
        [](auto& t) { t.Defaults();t.template Base<CTask>(); });
    static SerSaveLoadHelper<LAiAttackerImpl> driverFields(LoadDriver,SaveDriver);
    static BlueprintType<CAcquireTargetTask> task("CAcquireTargetTask",".?AVCAcquireTargetTask@Moho@@",DescribeTask);
    static SerSaveLoadHelper<CAcquireTargetTask> fields(LoadTask,SaveTask);

    // The reflected vectors hold unowned links. The attacker's own arrays
    // transfer ownership through the separate fields in AttackerArchive.cpp.
    RPointerType<UnitWeapon>::Get();                                         // 0x69af10
    RPointerType<CAcquireTargetTask>::Get();                                 // 0x69af90
    RTYPE_RegisterVector<UnitWeapon*>(                                      // 0x69dc60
        ".?AV?$vector@PAVUnitWeapon@Moho@@V?$allocator@PAVUnitWeapon@Moho@@@std@@@std@@");
    RTYPE_RegisterVector<CAcquireTargetTask*>(                              // 0x69dcd0
        ".?AV?$vector@PAVCAcquireTargetTask@Moho@@V?$allocator@PAVCAcquireTargetTask@Moho@@@std@@@std@@");
}
} // namespace Moho

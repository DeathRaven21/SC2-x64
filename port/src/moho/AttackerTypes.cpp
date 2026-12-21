#include "AttackerTypes.h"
#include "AiAttackerImpl.h"
#include "BlueprintType.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
using namespace gpg;
using Channel=Broadcaster<EAiAttackerEvent>;
constexpr REnumValue events[]={                                              // 0x692b70
    {AIATTACKEVENT_AcquiredDesiredTarget,"AIATTACKEVENT_AcquiredDesiredTarget"},
    {AIATTACKEVENT_OutOfRange,"AIATTACKEVENT_OutOfRange"},
    {AIATTACKEVENT_Success,"AIATTACKEVENT_Success"}
};

template<class T,class Base>
void RegisterBase(BlueprintType<T>& type,T& object,Base* base) {
    auto* t=RTYPE_Of<Base>();
    int offset=int(reinterpret_cast<std::uintptr_t>(base)-reinterpret_cast<std::uintptr_t>(&object));
    type.AddBase({t->GetName(),t,offset});
}

void DescribeInterface(BlueprintType<IAiAttacker>& type) {                    // 0x692d80
    CAiAttackerImpl sample;
    auto& base=static_cast<IAiAttacker&>(sample);
    RegisterBase(type,base,static_cast<Channel*>(&base));                     // 0x69cbb0
}

void DescribeAttacker(BlueprintType<CAiAttackerImpl>& type) {                 // 0x693080
    CAiAttackerImpl sample;
    RegisterBase(type,sample,static_cast<IAiAttacker*>(&sample));             // 0x69ccb0
    RegisterBase(type,sample,static_cast<CScriptObject*>(&sample));           // 0x69cd10
}

void Load(ReadArchive* a,void* p,int,RRef*) {                                // 0x69cc10
    RRef owner{};
    auto* base=static_cast<Channel*>(static_cast<IAiAttacker*>(p));
    a->Read(RTYPE_Of<Channel>(),base,&owner);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                               // 0x69cc60
    RRef owner{};
    auto* base=static_cast<Channel*>(static_cast<IAiAttacker*>(p));
    a->Write(RTYPE_Of<Channel>(),base,&owner);
}
} // namespace

void ATTACKER_RegisterTypes() {
    CScriptObject::RegisterReflection();
    detail::RegisterSerializedEnum<EAiAttackerEvent>("EAiAttackerEvent",
        ".?AW4EAiAttackerEvent@Moho@@","AIATTACKEVENT_",events);
    RegisterBroadcaster<EAiAttackerEvent>(".?AV?$Broadcaster@W4EAiAttackerEvent@Moho@@@Moho@@",
                                         ".?AV?$Listener@W4EAiAttackerEvent@Moho@@@Moho@@");
    static BlueprintType<IAiAttacker> base("IAiAttacker",".?AVIAiAttacker@Moho@@",DescribeInterface);
    static SerSaveLoadHelper<IAiAttacker> fields(Load,Save);
    static BlueprintType<CAiAttackerImpl> type("CAiAttackerImpl",".?AVCAiAttackerImpl@Moho@@",DescribeAttacker);
}

ReadArchive& ReadAttacker(ReadArchive& a,IAiAttacker*& target,RRef* owner) {   // 0x7eb550
    auto* p=a.ReadPointer(owner);
    target=p->mObj ? static_cast<IAiAttacker*>(REF_UpcastStatic({p->mObj,p->mType},
                                                                RTYPE_Of<IAiAttacker>()).mObj) : nullptr;
    return a;
}

WriteArchive& WriteAttacker(WriteArchive& a,IAiAttacker* target,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(target),kTrackUnowned,owner);               // 0x7adb50
    return a;
}
} // namespace Moho

#include "EconomyEventArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "EconomyEvent.h"
#include "SimEconomyArchive.h"
#include "Unit.h"

namespace Moho {
using namespace gpg;
using namespace archive_fields;
namespace {
void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {             // 0x8a70a0
    result->SetUnowned(REF_MakeDynamic(new CEconomyEvent),0);
}

template<class Archive>
void Fields(Archive* a,void* object,int,RRef*) {                               // 0x8a7c30, 0x8a7d60
    auto& event=*static_cast<CEconomyEvent*>(object);
    Field<CScriptEvent>(*a,event);
    auto* unit=event.mUnit.Get();
    TransferUnowned(*a,unit);
    if constexpr (std::is_same_v<Archive,ReadArchive>) event.mUnit.Set(unit);
    Field(*a,event.mCost);
    TransferOwned(*a,event.mRequest);
    Field(*a,event.mCallback);
    Value(*a,event.mRemaining);
    Value(*a,event.mDuration);
}
} // namespace

void ECON_RegisterEventArchive() {
    Unit::RegisterReflection();
    CScriptEvent::RegisterReflection();
    ECON_RegisterSimArchive();
    static BlueprintType<CEconomyEvent> type("CEconomyEvent",".?AVCEconomyEvent@Moho@@",
        [](auto& t){ t.template Base<CScriptEvent>(); });                      // 0x8a69f0
    static SerConstructHelper<CEconomyEvent> create(Construct,
        [](void* p){ delete static_cast<CEconomyEvent*>(p); });
    static SerSaveLoadHelper<CEconomyEvent> fields(Fields<ReadArchive>,Fields<WriteArchive>);
    RPointerType<CEconomyEvent>::Get();
}

RType* CEconomyEvent::GetClass() const { return RTYPE_Of<CEconomyEvent>(); }    // 0x8a6940
RRef CEconomyEvent::GetDerivedObjectRef() { return {this,GetClass()}; }         // 0x8a6960

void UNIT_TransferEvents(WriteArchive& a,Unit& unit) {
    for (const auto& link:unit.mEconomyEvents) {
        if (auto* event=link.Get()) {
            RRef owner{};
            a.WritePointer(REF_MakeDynamic(event),kTrackOwned,&owner);          // 0x7a6ef0
        }
    }
    RRef owner{};
    a.WritePointer({nullptr,RTYPE_Of<CEconomyEvent*>()},kTrackOwned,&owner);    // 0x7a6f20
}

void UNIT_TransferEvents(ReadArchive& a,Unit& unit) {
    for (;;) {
        RRef owner{};
        auto* info=a.ReadPointer(&owner);                                      // 0x7a6f50
        if (!info->mObj) break;
        auto ref=REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<CEconomyEvent>());
        auto* event=static_cast<CEconomyEvent*>(ref.mObj);
        if (!event) break;
        // ReadPointer can also resolve an earlier reference or a borrowed
        // pre-registered address. Only adopt newly constructed objects.
        if (info->mState==kTrackUnowned) {
            info->mState=kTrackOwned;
            AdoptEconomyEvent(unit,std::unique_ptr<CEconomyEvent>(event));
        } else {
            RelinkEconomyEvent(unit,*event);
        }
    }
}
} // namespace Moho

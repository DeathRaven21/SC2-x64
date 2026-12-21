#include "AiTransportEvents.h"
#include "Unit.h"
#include "AiTransportImpl.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
using namespace gpg;
using Channel=Broadcaster<EAiTransportEvent>;
constexpr REnumValue events[]={                                                // 0x6a25d0
    {AITRANSPORTEVENT_LoadFailed,"AITRANSPORTEVENT_LoadFailed"},
    {AITRANSPORTEVENT_Load,"AITRANSPORTEVENT_Load"},
    {AITRANSPORTEVENT_Unload,"AITRANSPORTEVENT_Unload"}
};

void Describe(BlueprintType<IAiTransport>& type) {                            // 0x6a2fd0, 0x6aba30
    CAiTransportImpl sample;
    auto* iface=static_cast<IAiTransport*>(&sample);
    auto* base=static_cast<Channel*>(iface);
    auto* channel=RTYPE_Of<Channel>();
    auto offset=std::uintptr_t(base)-std::uintptr_t(iface);
    type.AddBase({channel->GetName(),channel,int(offset)});
}
template<class Archive>
void Fields(Archive* a,void* object,int,RRef*) {                               // 0x6aba90, 0x6abae0
    archive_fields::Field<Channel>(*a,*static_cast<IAiTransport*>(object));
}
} // namespace

void TRANSPORT_RegisterEvents() {
    detail::RegisterSerializedEnum<EAiTransportEvent>("EAiTransportEvent",
        ".?AW4EAiTransportEvent@Moho@@","AITRANSPORTEVENT_",events);
    RegisterBroadcaster<EAiTransportEvent>(
        ".?AV?$Broadcaster@W4EAiTransportEvent@Moho@@@Moho@@",
        ".?AV?$Listener@W4EAiTransportEvent@Moho@@@Moho@@");
    static BlueprintType<IAiTransport> iface("IAiTransport",".?AVIAiTransport@Moho@@",Describe);
    static SerSaveLoadHelper<IAiTransport> serializer(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho

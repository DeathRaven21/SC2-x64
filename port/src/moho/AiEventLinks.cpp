#include "AiEventLinks.h"
#include "BlueprintType.h"
#include "gpg/RVectorType.h"

namespace gpg {
// The manager stores an index of unowned events before writing their
// owners. A signed key is one raw word, and the vector is a typed field.
template<> void RMapType<int,std::vector<Moho::AiSkirmishEvent*>>::Load(      // 0x937f50
    ReadArchive* a,void* p,int,RRef* owner) {
    auto& map=*static_cast<Map*>(p);
    unsigned count=0;
    a->ReadUInt(&count);
    map.clear();
    for (unsigned n=0;n<count;++n) {
        int key=0;
        std::vector<Moho::AiSkirmishEvent*> list;
        a->ReadInt(&key);
        a->Read(RTYPE_Of<decltype(list)>(),&list,owner);
        map.emplace(key,std::move(list));
    }
}
template<> void RMapType<int,std::vector<Moho::AiSkirmishEvent*>>::Save(      // 0x9380e0
    WriteArchive* a,void* p,int,RRef* owner) {
    auto& map=*static_cast<Map*>(p);
    a->WriteUInt(unsigned(map.size()));
    for (auto& entry:map) {
        a->WriteInt(entry.first);
        a->Write(RTYPE_Of<std::vector<Moho::AiSkirmishEvent*>>(),&entry.second,owner);
    }
}
} // namespace gpg

namespace Moho {
void STRATEGY_RegisterEventLinks() {
    static BlueprintType<AiSkirmishEvent> event("AiSkirmishEvent",             // 0x934a20
        ".?AUAiSkirmishEvent@Moho@@",[](auto& type) { type.mVersion=1; });
    static BlueprintType<AiSkirmishResponse> response("AiSkirmishResponse",   // 0x9352b0
        ".?AUAiSkirmishResponse@Moho@@",[](auto& type) { type.mVersion=1; });
    gpg::RPointerType<AiSkirmishEvent>::Get();                                // 0x938460
    gpg::RPointerType<AiSkirmishResponse>::Get();                             // 0x938500
    gpg::RTYPE_RegisterVector<AiSkirmishEvent*>(                              // 0x93b920
        ".?AV?$vector@PAUAiSkirmishEvent@Moho@@V?$allocator@PAUAiSkirmishEvent@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<AiSkirmishResponse*>(                           // 0x93b9f0
        ".?AV?$vector@PAUAiSkirmishResponse@Moho@@V?$allocator@PAUAiSkirmishResponse@Moho@@@std@@@std@@");
    static gpg::RMapType<int,std::vector<AiSkirmishEvent*>> links(             // 0x93b990
        ".?AV?$map@HV?$vector@PAUAiSkirmishEvent@Moho@@V?$allocator@PAUAiSkirmishEvent@Moho@@@std@@@std@@"
        "U?$less@H@2@V?$allocator@U?$pair@$$CBHV?$vector@PAUAiSkirmishEvent@Moho@@"
        "V?$allocator@PAUAiSkirmishEvent@Moho@@@std@@@std@@@std@@@2@@std@@");
}
} // namespace Moho

#include "AiTransportCollections.h"
#include "AiTransportRecords.h"
#include "Unit.h"
#include "AiTransportImpl.h"
#include "gpg/RMapType.h"
#include "gpg/RVectorType.h"

namespace gpg {
using AttachPoints=Moho::CAiTransportImpl::Bones;

// The tree writes each key directly, then a typed vector. The archive can
// contain duplicate names. Reading consumes all entries and keeps the first.
template<> void RMapType<std::string,AttachPoints>::Load(ReadArchive* a,void* p,int,RRef* owner) { // 0x6a92b0
    auto& m=*static_cast<Map*>(p);
    unsigned n;
    a->ReadUInt(&n);
    m.clear();
    for (unsigned j=0;j<n;++j) {
        std::string key;
        AttachPoints points;
        a->ReadString(&key);
        a->Read(RTYPE_Of<AttachPoints>(),&points,owner);
        m.emplace(std::move(key),std::move(points));
    }
}
template<> void RMapType<std::string,AttachPoints>::Save(WriteArchive* a,void* p,int,RRef* owner) { // 0x6a94b0
    auto& m=*static_cast<Map*>(p);
    a->WriteUInt(static_cast<unsigned>(m.size()));
    for (auto& entry:m) {
        a->WriteString(entry.first);
        a->Write(RTYPE_Of<AttachPoints>(),&entry.second,owner);
    }
}
} // namespace gpg

namespace Moho {
void TRANSPORT_RegisterCollections() {
    TRANSPORT_RegisterRecords();
    gpg::RTYPE_RegisterVector<CAiTransportImpl::Attachment>(                       // 0x6acf80
        ".?AV?$vector@USAiReservedTransportBone@Moho@@V?$allocator@USAiReservedTransportBone@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<CAiTransportImpl::Bone>(                             // 0x6acff0
        ".?AV?$vector@USAttachPoint@Moho@@V?$allocator@USAttachPoint@Moho@@@std@@@std@@");
    static gpg::RMapType<std::string,CAiTransportImpl::Bones> tree(                 // 0x6ad060
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"
        "V?$vector@USAttachPoint@Moho@@V?$allocator@USAttachPoint@Moho@@@std@@@2@"
        "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@"
        "V?$allocator@U?$pair@$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"
        "V?$vector@USAttachPoint@Moho@@V?$allocator@USAttachPoint@Moho@@@std@@@2@@std@@@2@@std@@");
}
} // namespace Moho

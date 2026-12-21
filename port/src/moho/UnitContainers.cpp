#include "UnitContainers.h"
#include "Unit.h"
#include "UnitRecords.h"
#include "gpg/RFastVectorType.h"
#include "gpg/RMapType.h"
#include "gpg/RVectorType.h"

namespace gpg {
// The unit armor tree has raw string/float pairs, without per-element
// type handles. Duplicate keys keep the first value (0x5154a0).
template<> void RMapType<std::string,float>::Load(ReadArchive* a,void* p,int,RRef*) { // 0x7a45c0
    auto& armor=*static_cast<Map*>(p);
    unsigned n;
    a->ReadUInt(&n);
    armor.clear();
    for (unsigned j=0;j<n;++j) {
        std::string name;
        float scale;
        a->ReadString(&name);
        a->ReadFloat(&scale);
        armor.emplace(std::move(name),scale);
    }
}
template<> void RMapType<std::string,float>::Save(WriteArchive* a,void* p,int,RRef*) { // 0x7a4700
    const auto& armor=*static_cast<const Map*>(p);
    a->WriteUInt(static_cast<unsigned>(armor.size()));
    for (const auto& pair:armor) {
        a->WriteString(pair.first);
        a->WriteFloat(pair.second);
    }
}
} // namespace gpg

namespace Moho {
void UNIT_RegisterContainers() {
    using Link=ScopedWeakPtr<Entity>;
    using WireLink=WeakPtr<Entity>;
    static_assert(sizeof(Link)==sizeof(WireLink) && std::is_standard_layout_v<Link>);
    UNIT_RegisterRecords();
    gpg::RTYPE_Register(&typeid(Link),gpg::RTYPE_Of<WireLink>(),".?AV?$WeakPtr@VEntity@Moho@@@Moho@@");
    gpg::RTYPE_RegisterFastVector<Link>(                                      // 0x7a7990
        ".?AV?$fastvector@V?$WeakPtr@VEntity@Moho@@@Moho@@@gpg@@");
    static gpg::RMapType<std::string,float> armor(                             // 0x7a7a70
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@M"
        "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@"
        "V?$allocator@U?$pair@$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@M@std@@@2@@std@@");
    // The reflected vector borrows its records. The owning list on Unit
    // has an independent wire format (0x7a1bd0, 0x7a1c60).
    gpg::RPointerType<TrackedDamage>::Get();                                  // 0x7a4aa0
    gpg::RTYPE_RegisterVector<TrackedDamage*>(                                // 0x7a7ad0
        ".?AV?$vector@PAUSUnitTrackedDamage@Moho@@V?$allocator@PAUSUnitTrackedDamage@Moho@@@std@@@std@@");
}
} // namespace Moho

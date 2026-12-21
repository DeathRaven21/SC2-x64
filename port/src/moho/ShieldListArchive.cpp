#include "ShieldListArchive.h"
#include "ArchiveFields.h"
#include "Shield.h"
#include "ShieldArchive.h"
#include "Sim.h"
#include "gpg/RListType.h"
#include <stdexcept>

namespace Moho {
void SHIELD_RegisterListArchive() {
    SHIELD_RegisterArchive();
    gpg::RPointerType<Shield>::Get();                                           // 0x8826f0
    gpg::RTYPE_RegisterList<Shield*>(                                          // 0x107ffe0
        ".?AV?$list@PAVShield@Moho@@V?$allocator@PAVShield@Moho@@@std@@@std@@");
}

// The simulation keeps borrowed Entity pointers. Its archive carries a typed
// list of Shield pointers whose owning records are in the entity database.
void WriteShields(gpg::WriteArchive& a,const Sim& sim) {                        // 0x882570
    std::list<Shield*> refs;
    for (auto* entity:sim.mShields) {
        auto* shield=dynamic_cast<Shield*>(entity);
        if (entity && !shield) throw std::logic_error("invalid simulation shield");
        refs.push_back(shield);
    }
    archive_fields::Field(a,refs);
}

void ReadShields(gpg::ReadArchive& a,Sim& sim) {                               // 0x8824a0
    std::list<Shield*> refs;
    archive_fields::Field(a,refs);
    sim.mShields.assign(refs.begin(),refs.end());
}
} // namespace Moho

#include "STIUnitCollections.h"
#include "gpg/RFastVectorType.h"

namespace Moho {
void STI_RegisterUnitCollections() {
    STI_RegisterUnitInfo();
    gpg::RTYPE_RegisterFastVector<UnitWeaponInfo>(".?AV?$fastvector@UUnitWeaponInfo@Moho@@@gpg@@");   // 0x6193c0
    gpg::RTYPE_RegisterFastVector<UnitAbilityInfo>(".?AV?$fastvector@UUnitAbilityInfo@Moho@@@gpg@@"); // 0x619430
    gpg::RTYPE_RegisterFastVector<UnitUpgrade>(".?AV?$fastvector@UUnitUpgrade@Moho@@@gpg@@");         // 0x6194a0
}
} // namespace Moho

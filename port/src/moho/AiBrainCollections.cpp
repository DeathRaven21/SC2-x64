#include "AiBrainCollections.h"
#include "BuildReserve.h"
#include "CoordsReflect.h"
#include "gpg/RVectorType.h"

namespace Moho {
void BRAIN_RegisterCollections() {
    COORDS_RegisterReflection();
    BUILD_RegisterReservations();                                            // 0x106cb90
    gpg::RTYPE_RegisterVector<SPointVector>(                                 // 0x6391c0
        ".?AV?$vector@USPointVector@Moho@@V?$allocator@USPointVector@Moho@@@std@@@std@@");
}
} // namespace Moho
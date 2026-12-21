#include "CommandVectors.h"
#include "CoordsReflect.h"

namespace Moho {
void STI_RegisterCommandVectors() {
    STI_RegisterStates();
    COORDS_RegisterReflection();
    gpg::RTYPE_RegisterFastVector<EntId>(".?AV?$fastvector@VEntId@Moho@@@gpg@@");          // 0x604120
    gpg::RTYPE_RegisterFastVector<SOCellPos>(".?AV?$fastvector@USOCellPos@Moho@@@gpg@@"); // 0x604190
}
} // namespace Moho

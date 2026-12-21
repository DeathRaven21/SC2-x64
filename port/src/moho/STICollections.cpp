#include "STICollections.h"
#include "gpg/RFastVectorType.h"
#include "gpg/RVectorType.h"

namespace Moho {

void STI_RegisterCollections() {
    STI_RegisterEntityInfo();
    gpg::RTYPE_RegisterFastVector<SSTIEntityAttachInfo>(                       // 0x60e000
        ".?AV?$fastvector@USSTIEntityAttachInfo@Moho@@@gpg@@");
    gpg::RTYPE_RegisterVector<SSTIEntityOrnamentInfo>(                          // 0x60e070
        ".?AV?$vector@USSTIEntityOrnamentInfo@Moho@@V?$allocator@USSTIEntityOrnamentInfo@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterFastVector<SSTIUVManipulatorInfo>(                      // 0x60e0e0
        ".?AV?$fastvector@USSTIUVManipulatorInfo@Moho@@@gpg@@");
    gpg::RTYPE_RegisterVector<SSTIUserThreadAnimationInfo>(                    // 0x60e150
        ".?AV?$vector@USSTIUserThreadAnimationInfo@Moho@@V?$allocator@USSTIUserThreadAnimationInfo@Moho@@@std@@@std@@");
}

} // namespace Moho

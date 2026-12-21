#include "AiItemLinks.h"
#include "AiItemArchive.h"
#include "gpg/RVectorType.h"

namespace Moho {
void STRATEGY_RegisterItemLinks() {
    STRATEGY_RegisterItems();
    gpg::RPointerType<AiSkirmishItem>::Get();                                 // 0x950090
    gpg::RTYPE_RegisterVector<AiSkirmishItem*>(                               // 0x951530
        ".?AV?$vector@PAVAiSkirmishItem@Moho@@V?$allocator@PAVAiSkirmishItem@Moho@@@std@@@std@@");
}
} // namespace Moho

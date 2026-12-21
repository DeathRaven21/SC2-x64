#include "AiStrategyMaps.h"
#include "gpg/RMapType.h"

namespace Moho {
void STRATEGY_RegisterMaps() {
    static gpg::RMapType<std::string,int> counts(                             // 0x9253b0
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H"
        "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@"
        "V?$allocator@U?$pair@$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H@std@@@2@@std@@");
    static gpg::RMapType<std::string,bool> flags(                             // 0x96d010
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@_N"
        "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@"
        "V?$allocator@U?$pair@$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@_N@std@@@2@@std@@");
}
} // namespace Moho

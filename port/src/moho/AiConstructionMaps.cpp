#include "AiConstructionMaps.h"
#include "AiConstructionUtility.h"
#include "BlueprintPointer.h"
#include "BuilderSites.h"
#include "STIStringMap.h"
#include "gpg/RMapType.h"
#include "gpg/RVectorType.h"

namespace Moho {
void CONSTRUCTION_RegisterMaps() {
    STI_RegisterStringMap();
    UNIT_RegisterBlueprintReflection();
    gpg::RPointerType<RUnitBlueprint>::Get();
    // Factory options reference the rules' blueprints. The archive tracks
    // their dynamic type but never takes ownership of a vector element.
    BlueprintPointerType();
    gpg::RTYPE_RegisterVector<RBlueprint*>(                                    // 0x1083b70
        ".?AV?$vector@PBVRBlueprint@Moho@@V?$allocator@PBVRBlueprint@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<AiConstructionUtility::StringMap>(                 // 0x1083b90
        ".?AV?$vector@V?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V12@U?$less@"
        "V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@V?$allocator@U?$pair@"
        "$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V12@@std@@@2@@std@@"
        "V?$allocator@V?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V12@U?$less@"
        "V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@V?$allocator@U?$pair@"
        "$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V12@@std@@@2@@std@@@2@@std@@");
    static gpg::RMapType<std::string,RUnitBlueprint*> templates(              // 0x1083bb0
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@PBVRUnitBlueprint@Moho@"
        "@U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@V?$allocator@U?$pair@"
        "$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@PBVRUnitBlueprint@Moho@@@std@"
        "@@2@@std@@");
}
} // namespace Moho

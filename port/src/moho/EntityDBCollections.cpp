#include "EntityDBCollections.h"
#include "EntitySet.h"
#include "IdPoolReflect.h"
#include "gpg/RListType.h"
#include "gpg/RMapType.h"

namespace Moho {
void ENTITYDB_RegisterCollections() {
    IDPOOL_RegisterReflection();
    ENTITYSET_RegisterReflection();
    // 0x1078390, 0x76f490 / 0x76f650. The key is a raw unsigned word.
    static gpg::RMapType<unsigned,IdPool> pools(
        ".?AV?$map@IVIdPool@Moho@@U?$less@I@std@@V?$allocator@U?$pair@$$CBIVIdPool@Moho@@@std@@@4@@std@@");
    // 0x10783b0, 0x76f720 / 0x76f7a0. Includes nulls and repeated aliases.
    gpg::RTYPE_RegisterList<Entity*>(".?AV?$list@PAVEntity@Moho@@V?$allocator@PAVEntity@Moho@@@std@@@std@@");
}
} // namespace Moho

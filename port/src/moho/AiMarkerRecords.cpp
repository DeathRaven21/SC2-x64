#include "AiMarkerRecords.h"
#include "AiMarker.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "MathReflect.h"
#include "gpg/RMapType.h"
#include "gpg/RVectorType.h"

namespace Moho {
using namespace gpg;
namespace {
// AiMarker stores the position first in memory and the name first on disk.
void Load(ReadArchive* a,void* p,int,RRef*) {                                 // 0x919560
    auto& marker=*static_cast<AiMarker*>(p);
    a->ReadString(&marker.mName);
    archive_fields::Field(*a,marker.mPosition);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                                 // 0x9195b0
    auto& marker=*static_cast<AiMarker*>(p);
    a->WriteString(marker.mName);
    archive_fields::Field(*a,marker.mPosition);
}
} // namespace

void MARKER_RegisterRecords() {
    MATH_RegisterReflection();
    static BlueprintType<AiMarker> type("AiMarker",".?AUAiMarker@Moho@@",nullptr);
    static SerSaveLoadHelper<AiMarker> fields(Load,Save);
    RTYPE_RegisterVector<AiMarker>(                                            // 0x1083e60
        ".?AV?$vector@UAiMarker@Moho@@V?$allocator@UAiMarker@Moho@@@std@@@std@@");
    static RMapType<int,AiMarkerUtility::List> categories(                      // 0x1083e80
        ".?AV?$map@HV?$vector@UAiMarker@Moho@@V?$allocator@UAiMarker@Moho@@@std@@@std@@U?$less@H@2@"
        "V?$allocator@U?$pair@$$CBHV?$vector@UAiMarker@Moho@@V?$allocator@UAiMarker@Moho@@@std@@@std@@@"
        "std@@@2@@std@@");
}
} // namespace Moho

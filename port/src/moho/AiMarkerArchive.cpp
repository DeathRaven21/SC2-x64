#include "AiMarker.h"
#include "AiGraphArchive.h"
#include "AiMarkerRecords.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "Sim.h"
#include "SimReflect.h"

namespace Moho {
using namespace gpg;
namespace {
template<class A> void Fields(A* a,void* p,int,RRef*) {                        // 0x91b6a0, 0x91b740
    auto& markers=*static_cast<AiMarkerUtility*>(p);
    archive_fields::TransferUnowned(*a,markers.mSim);
    archive_fields::Field(*a,markers.mMarkers);
    SGraphManager graph{markers.mTrees,markers.mGraphDistance};
    archive_fields::Field(*a,graph);
}
} // namespace

RType* AiMarkerUtility::GetClass() const { return RTYPE_Of<AiMarkerUtility>(); }
RRef AiMarkerUtility::GetDerivedObjectRef() { return {this,GetClass()}; }

void AiMarkerUtility::RegisterArchive() {
    SIM_RegisterReflection();
    MARKER_RegisterRecords();
    GRAPH_RegisterArchive();
    static BlueprintType<AiMarkerUtility> type(                                 // 0x914620
        "AiMarkerUtility",".?AVAiMarkerUtility@Moho@@",
        [](auto& t){
            t.Defaults();
            t.mVersion=1;
            t.mFuncs[0]=reinterpret_cast<void*>(+[](RRef* out){                 // 0x9182b0
                *out=REF_MakeDynamic(new AiMarkerUtility(ArchiveTag{}));
                return out;
            });
            t.mFuncs[3]=reinterpret_cast<void*>(+[](RRef* out,void* place){     // 0x918350
                *out=REF_MakeDynamic(place ? new (place) AiMarkerUtility(ArchiveTag{}) : nullptr);
                return out;
            });
        });
    static SerSaveLoadHelper<AiMarkerUtility> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho

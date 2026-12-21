#include "AiConstructionUtility.h"
#include "AiConstructionMaps.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "Sim.h"
#include "SimReflect.h"

namespace Moho {
using namespace gpg;
namespace {
template<class A> void Fields(A* a,void* p,int,RRef*) {                        // 0x910d40, 0x910e20
    auto& utility=*static_cast<AiConstructionUtility*>(p);
    archive_fields::TransferUnowned(*a,utility.mSim);
    archive_fields::Field(*a,utility.mBuildingIdToType);
    archive_fields::Field(*a,utility.mBuildingTypeToId);
    archive_fields::Field(*a,utility.mTemplates);
    archive_fields::Value(*a,utility.mInitialized);
}
} // namespace

RType* AiConstructionUtility::GetClass() const { return RTYPE_Of<AiConstructionUtility>(); }
RRef AiConstructionUtility::GetDerivedObjectRef() { return {this,GetClass()}; }

void AiConstructionUtility::RegisterArchive() {
    SIM_RegisterReflection();
    CONSTRUCTION_RegisterMaps();
    static BlueprintType<AiConstructionUtility> type(                           // 0x90c350
        "AiConstructionUtility",".?AVAiConstructionUtility@Moho@@",
        [](auto& t){ t.Defaults(); t.mVersion=1; });
    static SerSaveLoadHelper<AiConstructionUtility> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho

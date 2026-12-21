#include "AiStrategyPoints.h"
#include "AiSkirmishStrategicManager.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using SkirmishPointEval=AiSkirmishStrategicManager::AttackTarget;

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {          // 0x970f80, 0x970ff0
    auto& point=*static_cast<SkirmishPointEval*>(p);
    Field(*a,point.position);
    Value(*a,point.priority);
    Value(*a,point.distance);
    Value(*a,point.threat);
}
} // namespace

void STRATEGY_RegisterPoints() {
    SKIRMISH_RegisterIntel();
    static BlueprintType<SkirmishPointEval> type("SkirmishPointEval",".?AUSkirmishPointEval@Moho@@",
        [](auto& t){t.mVersion=1;});                                         // 0x967760
    static SerSaveLoadHelper<SkirmishPointEval> serializer(Fields<ReadArchive>,Fields<WriteArchive>);
    RTYPE_RegisterVector<AiSkirmishIntelData>(                                // 0x96cf50
        ".?AV?$vector@UAiSkirmishIntelData@Moho@@V?$allocator@UAiSkirmishIntelData@Moho@@@std@@@std@@");
    RTYPE_RegisterVector<SkirmishPointEval>(                                  // 0x96d070
        ".?AV?$vector@USkirmishPointEval@Moho@@V?$allocator@USkirmishPointEval@Moho@@@std@@@std@@");
}
} // namespace Moho

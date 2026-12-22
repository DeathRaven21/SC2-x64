#include "AiDefenseArchive.h"
#include "AiStrategyMaps.h"
#include "AiStrategyVector.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "MathReflect.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using Defense=AiSkirmishDefensivePoint;

template<class Archive> void Query(Archive* a,void* p,int,RRef*) {           // 0x95e640, 0x95e680
    auto& index=*static_cast<SkirmishPositionIndex*>(p);
    Value(*a,index.jumps);
    Value(*a,index.step);
    if constexpr (std::is_same_v<Archive,ReadArchive>) a->ReadUInt(&index.index);
    else a->WriteUInt(index.index);
}

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {             // 0x95ede0
    out->SetUnowned(REF_MakeDynamic(new Defense),0);
}

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {          // 0x96f040, 0x96f100
    auto& point=*static_cast<Defense*>(p);
    Field(*a,point.mDefenses);
    Value(*a,point.mOccupied);
    Field(*a,point.mPosition);
    Field(*a,point.mPositionSlots);
}
} // namespace

void STRATEGY_RegisterDefenses() {
    MATH_RegisterReflection();
    STRATEGY_RegisterMaps();
    static BlueprintType<SkirmishPositionIndex> query("AiSkirmishQueryData",
        ".?AUAiSkirmishQueryData@Moho@@",nullptr);                            // 0x95e510
    static SerSaveLoadHelper<SkirmishPositionIndex> data(Query<ReadArchive>,Query<WriteArchive>);
    RTYPE_RegisterVector<SkirmishPositionIndex>(                             // 0x9252e0
        ".?AV?$vector@UAiSkirmishQueryData@Moho@@V?$allocator@UAiSkirmishQueryData@Moho@@@std@@@std@@");

    static BlueprintType<Defense> point("AiSkirmishDefensivePoint",
        ".?AUAiSkirmishDefensivePoint@Moho@@",nullptr);                       // 0x95ec10
    static SerConstructHelper<Defense> create(Construct,[](void* p){delete static_cast<Defense*>(p);});
    static SerSaveLoadHelper<Defense> fields(Fields<ReadArchive>,Fields<WriteArchive>);
    // The manager owns the points. The reflected vector contains borrowed
    // pointers which can repeat and may refer to the same tracked allocation.
    RPointerType<Defense>::Get();
    RTYPE_RegisterVector<Defense*>(                                         // 0x96cee0
        ".?AV?$vector@PAUAiSkirmishDefensivePoint@Moho@@V?$allocator@PAUAiSkirmishDefensivePoint@Moho@@@std@@@std@@");
}
} // namespace Moho

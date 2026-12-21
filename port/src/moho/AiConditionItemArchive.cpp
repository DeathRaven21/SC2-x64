#include "AiConditionItemArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "SkirmishBlueprint.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {         // 0x92e440, 0x92e510
    auto& item=*static_cast<AiConditionItem*>(p);
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    Field(*a,item.mType);
    Value(*a,item.mResult);
    if constexpr (reading) a->ReadString(&item.mBase);
    else a->WriteString(item.mBase);
    auto* blueprint=const_cast<RAiSkirmishItemBlueprint*>(item.mItem);
    TransferUnowned(*a,blueprint);
    if constexpr (reading) item.mItem=blueprint;
    // The retained status and the original rule have separate type tags.
    Field(*a,item.mSpec);
    Value(*a,item.mOnDemand);
}
} // namespace

void CONDITION_RegisterItems() {
    SKIRMISH_RegisterReflection();
    static BlueprintType<AiConditionItem> item("AiConditionItem",".?AVAiConditionItem@Moho@@",
        [](auto& t){ t.Defaults(); t.mVersion=1; });                          // 0x92b200
    static SerSaveLoadHelper<AiConditionItem> fields(Fields<ReadArchive>,Fields<WriteArchive>);
    RPointerType<AiConditionItem>::Get();
    RTYPE_RegisterVector<AiConditionItem*>(                                   // 0x92d400
        ".?AV?$vector@PAVAiConditionItem@Moho@@V?$allocator@PAVAiConditionItem@Moho@@@std@@@std@@");
}
} // namespace Moho

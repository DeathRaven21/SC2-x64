#include "AiItemArchive.h"
#include "AiSkirmishItem.h"
#include "AiSkirmishTypes.h"
#include "ArchiveFields.h"
#include "CAiBrain.h"
#include "SkirmishBlueprint.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class A> void Fields(A* a,void* p,int,RRef*) {                     // 0x94c770, 0x94c850
    auto& item=*static_cast<AiSkirmishItem*>(p);
    auto text=[&](std::string& s) {
        if constexpr (std::is_same_v<A,ReadArchive>) a->ReadString(&s);
        else a->WriteString(s);
    };
    TransferUnowned(*a,item.mBrain);
    text(item.mName);
    Value(*a,item.mPriority);
    Value(*a,item.mValid);
    auto* blueprint=const_cast<RAiSkirmishItemBlueprint*>(item.mBlueprint);
    TransferUnowned(*a,blueprint);
    if constexpr (std::is_same_v<A,ReadArchive>) item.mBlueprint=blueprint;
    text(item.mBaseName);
    Value(*a,item.mCount);
    Field(*a,item.mConditions);
    Value(*a,item.mStarts);
    Value(*a,item.mShared);
}
template<class T,class A> void Derived(A* a,void* p,int,RRef*) {             // 0x94c990, 0x94ca20, 0x94cab0
    Field(*a,static_cast<AiSkirmishItem&>(*static_cast<T*>(p)));
}
template<class T> void RegisterDerived() {
    static SerSaveLoadHelper<T> fields(Derived<T,ReadArchive>,Derived<T,WriteArchive>);
}
} // namespace

void STRATEGY_RegisterItems() {
    UNIT_RegisterAiLinks();
    CAiBrain::RegisterReflection();
    SKIRMISH_RegisterReflection();
    RTYPE_RegisterVector<unsigned>(".?AV?$vector@IV?$allocator@I@std@@@std@@");
    RTYPE_RegisterVector<std::vector<unsigned>>(                             // 0x94b920
        ".?AV?$vector@V?$vector@IV?$allocator@I@std@@@std@@V?$allocator@V?$vector@IV?$allocator@I@std@@@std@@@2@@std@@");
    static SerSaveLoadHelper<AiSkirmishItem> fields(Fields<ReadArchive>,Fields<WriteArchive>);
    RegisterDerived<AiSkirmishEngineerItem>();
    RegisterDerived<AiSkirmishFactoryItem>();
    RegisterDerived<AiSkirmishFormItem>();
}
} // namespace Moho

#include "AiSkirmishTypes.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishItem.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "Platoon.h"
#include "Unit.h"
#include <type_traits>

namespace Moho {
namespace {
using namespace gpg;

// 0x947a30 sets validity before any fields are read. Keep this behavior
// specific to reflected construction. Blank native planning records can
// still start inactive until configured.
template<class T> RRef* Construct(RRef* out,void* place) {                    // 0x94ad10
    auto* item=place ? new (place) T:nullptr;
    if (item) item->mValid=true;
    *out=REF_MakeDynamic(item);
    return out;
}
template<class T> RRef* NewItem(RRef* out) {                                  // 0x94ac70
    auto* item=new T;
    item->mValid=true;
    *out=REF_MakeDynamic(item);
    return out;
}

template<class T> void RegisterItem(const char* name,const char* descriptor) {
    static BlueprintType<T> type(name,descriptor,[](auto& t) {
        t.Defaults();
        t.mVersion=1;
        t.mFuncs[0]=reinterpret_cast<void*>(&NewItem<T>);
        t.mFuncs[3]=reinterpret_cast<void*>(&Construct<T>);
        if constexpr (!std::is_same_v<T,AiSkirmishItem>) t.template Base<AiSkirmishItem>();
    });
}

template<class Archive> void Links(Archive& a,Unit& u) {
    archive_fields::TransferUnowned(a,u.mSkirmishBase);                        // 0x7ad4f0, 0x7ad550
    archive_fields::TransferUnowned(a,u.mSkirmishItem);                        // 0x7ad580, 0x7ad5e0
    archive_fields::TransferUnowned(a,u.mPlatoon);                             // 0x7ad610, 0x7ad680
}
} // namespace

void UNIT_RegisterAiLinks() {
    CPlatoon::RegisterReflection();
    static BlueprintType<AiSkirmishBase> base("AiSkirmishBase",".?AVAiSkirmishBase@Moho@@",
        [](auto& t) {                                                         // 0x91ffc0
            t.Defaults();
            t.mVersion=1;
            t.template Base<CScriptObject>();
        });
    RegisterItem<AiSkirmishItem>("AiSkirmishItem",".?AVAiSkirmishItem@Moho@@"); // 0x9480a0
    RegisterItem<AiSkirmishEngineerItem>("AiSkirmishEngineerItem",            // 0x948720
        ".?AVAiSkirmishEngineerItem@Moho@@");
    RegisterItem<AiSkirmishFactoryItem>("AiSkirmishFactoryItem",              // 0x9491e0
        ".?AVAiSkirmishFactoryItem@Moho@@");
    RegisterItem<AiSkirmishFormItem>("AiSkirmishFormItem",".?AVAiSkirmishFormItem@Moho@@"); // 0x949760
}
void UNIT_TransferAiLinks(ReadArchive& a,Unit& u) { Links(a,u); }
void UNIT_TransferAiLinks(WriteArchive& a,Unit& u) { Links(a,u); }
} // namespace Moho

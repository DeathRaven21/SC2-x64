#include "AiBaseArchive.h"
#include "AiDefenseArchive.h"
#include "AiManagerArchive.h"
#include "AiResourceArchive.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "ArchiveFields.h"
#include "CAiBrain.h"
#include "SkirmishBlueprint.h"
#include "gpg/RMapType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void Resources(ReadArchive& a,AiSkirmishBase& base) {
    auto& owner=base.mState->mBudget;
    TransferOwned(a,owner);
    base.mResources=owner.get();
}
void Resources(WriteArchive& a,AiSkirmishBase& base) {
    RRef owner{};
    a.WritePointer(REF_MakeDynamic(base.mResources),kTrackOwned,&owner);
}

// The original writes +0x74 twice. Its typed map replaces all entries.
// The trailing untyped sequence assigns each key, including repetitions.
using Counts=std::map<std::string,int>;
void CountsAgain(ReadArchive& a,Counts& counts) {
    unsigned size=0;
    a.ReadUInt(&size);
    for (unsigned i=0;i<size;++i) {
        std::string key;
        int value=0;
        a.ReadString(&key);
        a.ReadInt(&value);
        counts[key]=value;
    }
}
void CountsAgain(WriteArchive& a,const Counts& counts) {
    a.WriteUInt(unsigned(counts.size()));
    for (const auto& entry:counts) {
        a.WriteString(entry.first);
        a.WriteInt(entry.second);
    }
}

template<class A> void Fields(A* a,void* p,int,RRef*) {                     // 0x925d60, 0x926060
    auto& base=*static_cast<AiSkirmishBase*>(p);
    auto& s=*base.mState;
    Field(*a,static_cast<CScriptObject&>(base));
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadString(&s.mName);
    else a->WriteString(s.mName);
    Value(*a,s.mEngineerCount);
    Value(*a,s.mEngineerLimit);
    Value(*a,s.mActive);
    TransferUnowned(*a,s.mBrain);
    TransferOwned(*a,s.mFactories);
    TransferOwned(*a,s.mEngineers);
    TransferOwned(*a,s.mFormations);
    Value(*a,s.mRadius);
    Field(*a,base.mPosition);
    Resources(*a,base);
    Field(*a,s.mUnitCounts);
    Value(*a,s.mNaval);
    Field(*a,s.mPositionSlots);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadUInt(&s.mMassAllied);
    else a->WriteUInt(s.mMassAllied);
    Field(*a,s.mMassPoints);
    TransferUnowned(*a,s.mBlueprint);
    Value(*a,base.mIncomeWeight);
    Value(*a,s.mMassTarget);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadUInt(&s.mMassBuilt);
    else a->WriteUInt(s.mMassBuilt);
    Value(*a,s.mNeedEngineer);
    CountsAgain(*a,s.mUnitCounts);
}
} // namespace

void STRATEGY_RegisterBases() {
    STRATEGY_RegisterManagers();
    STRATEGY_RegisterResources();
    STRATEGY_RegisterDefenses();
    SIMRESOURCES_RegisterReflection();
    // This reflected index borrows each base. The strategic manager has a
    // separate owned-pointer stream for its own base table.
    RPointerType<AiSkirmishBase>::Get();                                     // 0x922960
    static RMapType<std::string,AiSkirmishBase*> index(                       // 0x1083fc0
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@PAVAiSkirmishBase@Moho@@"
        "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@V?$allocator@U?$pair@"
        "$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@PAVAiSkirmishBase@Moho@@@std@@@2@@std@@");
    static SerSaveLoadHelper<AiSkirmishBase> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
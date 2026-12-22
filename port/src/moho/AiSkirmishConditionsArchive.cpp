#include "AiSkirmishConditionsArchive.h"
#include "AiConditionItemArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "CAiBrain.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using Conditions=AiSkirmishConditions;

void Entries(ReadArchive& a,Conditions& task) {
    unsigned count=0;
    a.ReadUInt(&count);
    // 0x92e0e0 appends into the existing array, even for in-place reads.
    for (unsigned i=0;i<count;++i) {
        std::unique_ptr<AiConditionItem> item;
        TransferOwned(a,item);
        ReserveConditionSlots(task.mEntries,1);
        task.mEntries.push_back(std::move(item));
    }
}
void Entries(WriteArchive& a,Conditions& task) {
    a.WriteUInt(unsigned(task.mEntries.size()));
    for (const auto& item:task.mEntries) TransferOwned(a,item);
}

// Both runtime queues use nonnegative indices. Their original type
// descriptor (0x1546ac0) and wire format are vector<int>.
void Indices(ReadArchive& a,std::vector<unsigned>& indices) {
    std::vector<int> saved;
    Field(a,saved);
    indices.assign(saved.begin(),saved.end());
}
void Indices(WriteArchive& a,const std::vector<unsigned>& indices) {
    std::vector<int> saved(indices.begin(),indices.end());
    Field(a,saved);
}

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {         // 0x92e090, 0x92e270
    auto& task=*static_cast<Conditions*>(p);
    // The thread serializes its non-owning task link. The brain claims the
    // same object once, regardless of which pointer the archive sees first.
    TransferUnowned(*a,task.mBrain);
    Entries(*a,task);
    Indices(*a,task.mCached);
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        int period=0;
        a->ReadInt(&period);
        task.mPeriod=unsigned(period);
        a->ReadUInt(&task.mNextCached);
    } else {
        a->WriteInt(int(task.mPeriod));
        a->WriteUInt(task.mNextCached);
    }
    Indices(*a,task.mQueries);
    if constexpr (std::is_same_v<Archive,ReadArchive>) a->ReadUInt(&task.mNextQuery);
    else a->WriteUInt(task.mNextQuery);
}
} // namespace

void CONDITION_RegisterArchive() {
    CAiBrain::RegisterReflection();
    TASK_RegisterReflection();
    CONDITION_RegisterItems();
    RTYPE_RegisterIntVector();
    static BlueprintType<Conditions> type("AiSkirmishConditions",".?AVAiSkirmishConditions@Moho@@",
        [](auto& t){ t.Defaults(); t.mVersion=1; t.template Base<CTask>(); });  // 0x928140
    static SerSaveLoadHelper<Conditions> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho

#include "DecalBufferArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "DecalBuffer.h"
#include "DecalHandleArchive.h"
#include "IdPoolReflect.h"
#include "Sim.h"
#include "SimReflect.h"

namespace Moho {
using namespace gpg;
namespace {
void Handles(ReadArchive& a,CDecalBuffer& buffer) {                            // 0x8b1890
    for (;;) {
        std::unique_ptr<CDecalHandle> owned;
        archive_fields::TransferOwned(a,owned);
        if (!owned) break;
        auto* item=owned.release();
        item->MoveToTailOf(&buffer.mHandles);
        if (auto expires=item->mInfo.mExpires) buffer.mExpires[expires].insert(item);
    }
}

void Handles(WriteArchive& a,CDecalBuffer& buffer) {                           // 0x8b1810
    auto& head=buffer.mHandles;
    for (auto* link=head.mNext;link!=&head;link=link->mNext) {
        RRef owner{};
        auto* item=static_cast<CDecalHandle*>(link);
        a.WritePointer(REF_MakeDynamic(item),kTrackOwned,&owner);
    }
    RRef owner{};
    a.WritePointer({},kTrackOwned,&owner);
}
template<class A> void Fields(A* a,void* p,int,RRef*) {                        // 0x8b6b80, 0x8b6bf0
    auto& buffer=*static_cast<CDecalBuffer*>(p);
    archive_fields::TransferUnowned(*a,buffer.mSim);
    archive_fields::Field(*a,buffer.mIds);
    Handles(*a,buffer);
    // Expiry buckets are rebuilt from the handles. Frame deltas stay local.
}
} // namespace

void DECAL_RegisterBufferArchive() {
    SIM_RegisterReflection();
    IDPOOL_RegisterReflection();
    DECAL_RegisterHandleArchive();
    static BlueprintType<CDecalBuffer> type("CDecalBuffer",".?AVCDecalBuffer@Moho@@",
        [](auto& t){ t.Defaults(); });                                        // 0x8b0980
    static SerSaveLoadHelper<CDecalBuffer> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho

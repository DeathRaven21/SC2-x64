#include "PositionQueryArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"
#include "CAiBrain.h"
#include "PositionQuery.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void SaveOwner(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* out) { // 0x857940
    TransferUnowned(*a,static_cast<PositionQuery*>(p)->mBrain);
    out->mState=kTrackUnowned;
}

void Construct(ReadArchive* a,int,RRef*,SerConstructResult* out) {           // 0x857b30
    CAiBrain* brain=nullptr;
    TransferUnowned(*a,brain);
    out->SetUnowned(REF_MakeDynamic(new PositionQuery(brain)),0);
}

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {         // 0x85d230, 0x85d2c0
    auto& query=*static_cast<PositionQuery*>(p);
    Field(*a,query.mResult);
    Field(*a,query.mCandidates);
    // The owner appears again in the ordinary fields. Transient predicates
    // stay untouched during an in-place read and start empty on construction.
    TransferUnowned(*a,query.mBrain);
}
} // namespace

void POSITION_RegisterArchive() {
    CAiBrain::RegisterReflection();
    BOUNDS_RegisterReflection();
    RTYPE_RegisterVector<PositionQuery::Point>(
        ".?AV?$vector@V?$Vector3@M@Wm3@@V?$allocator@V?$Vector3@M@Wm3@@@std@@@std@@");
    static BlueprintType<PositionQuery> type("PositionQuery",".?AVPositionQuery@Moho@@",
        [](auto& t){t.mVersion=1;});                                         // 0x8577d0
    static SerSaveConstructHelper<PositionQuery> save(SaveOwner);
    static SerConstructHelper<PositionQuery> create(
        Construct,[](void* p){delete static_cast<PositionQuery*>(p);});
    static SerSaveLoadHelper<PositionQuery> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho

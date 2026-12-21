#include "AiTransportReflect.h"
#include "Unit.h"
#include "AiTransportCollections.h"
#include "AiTransportEvents.h"
#include "AiTransportImpl.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {               // 0x6a6f80
    out->SetUnowned(REF_MakeDynamic(new CAiTransportImpl),0);
}

void Index(ReadArchive& a,unsigned& i) {
    int v;
    a.ReadInt(&v);
    i=static_cast<unsigned>(v);
}
void Index(WriteArchive& a,unsigned i) { a.WriteInt(static_cast<int>(i)); }

template<class Archive>
void Fields(Archive* a,void* object,int,RRef*) {                               // 0x6aec60, 0x6aef90
    auto& t=*static_cast<CAiTransportImpl*>(object);
    Field<IAiTransport>(*a,t);
    TransferUnowned(*a,t.mUnit);
    Field<WeakPtr<Unit>>(*a,t.mLinkedUnit);
    Value(*a,t.mStaging);
    Value(*a,t.mTeleporter);
    Value(*a,t.mTerminus);
    Value(*a,t.mMode);
    Index(*a,t.mLandingIndex);
    Index(*a,t.mLaunchIndex);
    Value(*a,t.mPickupDelay);
    Field(*a,t.mWaiting);
    Field(*a,t.mStored);
    Field(*a,t.mPickup);
    Field(*a,t.mAttached);
    Field<STransportPickUpInfo>(*a,t);

    // 0x6afd90 loads a borrowed formation. Do not adopt a separately
    // tracked formation or release a local owner if the pointer is unchanged.
    auto* formation=t.WaitingFormation();
    TransferUnowned(*a,formation);
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        if (t.mWaitingFormation.get()!=formation) t.mWaitingFormation.reset();
        t.mBorrowedFormation=t.mWaitingFormation ? nullptr:formation;
    }

    Field(*a,t.mLoadHeading);
    Field(*a,t.mLaunching);
    Value(*a,t.mUsed);
    Value(*a,t.mSlots);
    Value(*a,t.mReserved);
    Field(*a,t.mBones);
    Field(*a,t.mLanding);
    Field(*a,t.mLaunching);  // Both x86 passes repeat the vector at +0x144.
}
} // namespace

void TRANSPORT_RegisterReflection() {
    TRANSPORT_RegisterEvents();
    TRANSPORT_RegisterCollections();
    FORMATION_RegisterReflection();
    static BlueprintType<CAiTransportImpl> type("CAiTransportImpl",".?AVCAiTransportImpl@Moho@@",
        [](auto& t) { t.template Base<IAiTransport>(); });
    static SerConstructHelper<CAiTransportImpl> create(Construct,[](void* p){delete static_cast<CAiTransportImpl*>(p);});
    static SerSaveLoadHelper<CAiTransportImpl> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho

#include "EffectTrailArchive.h"
#include "ArchiveFields.h"
#include "EffectBaseArchive.h"
#include "EffectBlueprint.h"
#include "RuntimeEffect.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class A> void Fields(A* a,void* p,int,RRef*) {                       // 0x757f80, 0x758090
    auto& trail=*static_cast<CEfxTrailEmitter*>(p);
    Field(*a,static_cast<CEffectImpl&>(trail));
    TransferUnowned(*a,trail.mBlueprint);
    Value(*a,trail.mPending);
    Value(*a,trail.mAge);
    Value(*a,trail.mTime);
    Value(*a,trail.mDistance);
    Field(*a,trail.mDirection);
    Value(*a,trail.mHasDirection);
    Value(*a,trail.mVisibility.visible);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadUInt(&trail.mVisibility.firstTick);
    else a->WriteUInt(trail.mVisibility.firstTick);
}
} // namespace

void EFFECT_RegisterTrailArchive() {
    EFFECT_RegisterBaseArchive();
    EFX_RegisterBlueprintReflection();
    static gpg::SerSaveLoadHelper<CEfxTrailEmitter> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}
} // namespace Moho

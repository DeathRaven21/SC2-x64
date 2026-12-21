#include "EffectEmitterArchive.h"
#include "ArchiveFields.h"
#include "EffectBaseArchive.h"
#include "EffectBlueprint.h"
#include "RuntimeEffect.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class A> void Fields(A* a,void* p,int,RRef*) {                       // 0x7418e0, 0x741bb0
    auto& emitter=*static_cast<CEfxEmitter*>(p);
    Field(*a,static_cast<CEffectImpl&>(emitter));
    Field(*a,emitter.mType);
    for (auto& curve:emitter.mCurves) Field(*a,curve);
    TransferUnowned(*a,emitter.mBlueprint);
    Value(*a,emitter.mEmission);
    Value(*a,emitter.mPending);
    Field(*a,emitter.mParticle);
    Value(*a,emitter.mPrepared);
    // The original uses the signed integer slot for the mask and the
    // history limit and the unsigned slot for the visibility timestamp.
    int mask=int(emitter.mCurveMask);
    Value(*a,mask);
    if constexpr (std::is_same_v<A,ReadArchive>) emitter.mCurveMask=unsigned(mask);
    Value(*a,emitter.mHistoryLimit);
    Value(*a,emitter.mVisibility.visible);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadUInt(&emitter.mVisibility.firstTick);
    else a->WriteUInt(emitter.mVisibility.firstTick);
    Field(*a,emitter.mPosition);
}
} // namespace

void EFFECT_RegisterEmitterArchive() {
    EFFECT_RegisterBaseArchive();
    EFX_RegisterBlueprintReflection();
    WORLDPARTICLE_RegisterReflection();
    detail::RegisterSerializedEnum<EmitterType>("EmitterType",".?AW4EmitterType@Moho@@");
    static gpg::SerSaveLoadHelper<CEfxEmitter> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}
} // namespace Moho

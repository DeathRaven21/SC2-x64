#include "EffectBeamArchive.h"
#include "ArchiveFields.h"
#include "EffectBaseArchive.h"
#include "RuntimeEffect.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class A> void Fields(A* a,void* p,int,RRef*) {                       // 0x739f50, 0x73a040
    auto& beam=*static_cast<CEfxBeam*>(p);
    Field(*a,static_cast<CEffectImpl&>(beam));
    Value(*a,beam.mBlend);
    Value(*a,beam.mVisibility.visible);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadUInt(&beam.mVisibility.firstTick);
    else a->WriteUInt(beam.mVisibility.firstTick);
    Field(*a,beam.mTarget);
    Field(*a,beam.mBeam);
    Value(*a,beam.mRefresh);
}
} // namespace

void EFFECT_RegisterBeamArchive() {
    EFFECT_RegisterBaseArchive();
    WORLDPARTICLE_RegisterReflection();
    static gpg::SerSaveLoadHelper<CEfxBeam> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}
} // namespace Moho

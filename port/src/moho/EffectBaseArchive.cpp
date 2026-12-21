#include "EffectBaseArchive.h"
#include "ArchiveFields.h"
#include "EffectInstanceArchive.h"
#include "MathReflect.h"
#include "RuntimeEffect.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class A> void Fields(A* a,void* p,int,RRef*) {                       // 0x73c8d0, 0x73ca00
    auto& effect=*static_cast<CEffectImpl*>(p);
    Field(*a,static_cast<IEffect&>(effect));
    Field(*a,static_cast<fastvector<float>&>(effect.mParameters));
    Field(*a,static_cast<managed_fastvector<ParticleTexturePtr>&>(effect.mTextures));
    Field(*a,effect.mSource);
    Value(*a,effect.mAttached);
    Field(*a,effect.mMatrix);
}
} // namespace

void EFFECT_RegisterBaseArchive() {
    EFFECT_RegisterInstanceArchive();
    EFFECT_RegisterVectors();
    ENTITY_RegisterRecords();
    MATH_RegisterReflection();
    static gpg::SerSaveLoadHelper<CEffectImpl> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}
} // namespace Moho

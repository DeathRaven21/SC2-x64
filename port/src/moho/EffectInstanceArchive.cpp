#include "EffectInstanceArchive.h"
#include "ArchiveFields.h"
#include "EffectManagerArchive.h"
#include "RuntimeEffect.h"

namespace Moho {
using namespace gpg;
namespace {
template<class A> void Fields(A* a,void* p,int,RRef*) {                       // 0x8a2d50, 0x8a2dc0
    auto& effect=dynamic_cast<CEffectImpl&>(*static_cast<IEffect*>(p));
    archive_fields::Field(*a,static_cast<CScriptObject&>(effect));
    // Manager ownership goes in the opposite direction. The intrusive
    // links themselves are reconstructed when that manager reads its list.
    archive_fields::TransferUnowned(*a,effect.mOwner);
    archive_fields::Value(*a,effect.mArmy);
}
} // namespace

void EFFECT_RegisterInstanceArchive() {
    EFFECT_RegisterManagerArchive();
    static SerSaveLoadHelper<IEffect> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho

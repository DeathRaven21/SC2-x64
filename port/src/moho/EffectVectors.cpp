#include "EffectVectors.h"
#include "ArchiveFields.h"
#include "gpg/RFastVectorType.h"

namespace gpg {
// 0x73b970 and 0x73b9d0 use the float archive slots directly. On write
// the x87 load/store pair quiets a signaling NaN before it reaches the stream.
template<> void RFastVectorType<float>::Load(ReadArchive* a,void* p,int,RRef*) {
    auto& values=*static_cast<Vector*>(p);
    unsigned count;
    a->ReadUInt(&count);
    values.resize(count,0);
    for (auto& value:values) a->ReadFloat(&value);
}

template<> void RFastVectorType<float>::Save(WriteArchive* a,void* p,int,RRef*) {
    auto& values=*static_cast<Vector*>(p);
    a->WriteUInt(unsigned(values.size()));
    for (float value:values) a->WriteFloat(LoadX87(value));
}
} // namespace gpg

namespace Moho {
void EFFECT_RegisterVectors() {
    PARTICLETEXTURE_RegisterReflection();
    gpg::RTYPE_RegisterFastVector<float>(".?AV?$fastvector@M@gpg@@");
    gpg::RTYPE_RegisterFastVector<ParticleTexturePtr>(
        ".?AV?$fastvector@V?$CountedPtr@VCParticleTexture@Moho@@@Moho@@@gpg@@");
}
} // namespace Moho

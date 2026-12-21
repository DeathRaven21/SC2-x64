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

// 0x73bc60 and 0x73bd20 also use the scalar archive slots. Strings can
// contain embedded zero bytes, and a read keeps the vector's current storage.
template<> void RFastVectorType<std::string>::Load(ReadArchive* a,void* p,int,RRef*) {
    auto& values=*static_cast<Vector*>(p);
    unsigned count=0;
    a->ReadUInt(&count);
    values.resize(count);
    for (auto& value:values) a->ReadString(&value);
}

template<> void RFastVectorType<std::string>::Save(WriteArchive* a,void* p,int,RRef*) {
    auto& values=*static_cast<Vector*>(p);
    a->WriteUInt(unsigned(values.size()));
    for (const auto& value:values) a->WriteString(value);
}
} // namespace gpg

namespace Moho {
void EFFECT_RegisterVectors() {
    PARTICLETEXTURE_RegisterReflection();
    gpg::RTYPE_RegisterFastVector<float>(".?AV?$fastvector@M@gpg@@");
    gpg::RTYPE_RegisterFastVector<ParticleTexturePtr>(
        ".?AV?$fastvector@V?$CountedPtr@VCParticleTexture@Moho@@@Moho@@@gpg@@");
    gpg::RTYPE_RegisterFastVector<std::string>(                               // 0x73c4e0
        ".?AV?$fastvector@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@gpg@@");
}
} // namespace Moho

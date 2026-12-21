#include "DecalInfoArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "DecalBuffer.h"
#include "MathReflect.h"
#include "gpg/RListType.h"

namespace Moho {
using namespace gpg;
namespace {
void Text(ReadArchive& a,std::string& value) { a.ReadString(&value); }
void Text(WriteArchive& a,std::string& value) { a.WriteString(value); }
void Expiry(ReadArchive& a,unsigned& value) { a.ReadUInt(&value); }
void Expiry(WriteArchive& a,unsigned value) { a.WriteUInt(value); }
void Id(ReadArchive& a,unsigned& value) {
    int id;
    a.ReadInt(&id);
    value=static_cast<unsigned>(id);
}
void Id(WriteArchive& a,unsigned value) { a.WriteInt(static_cast<int>(value)); }

template<class A> void Fields(A* a,void* p,int,RRef*) {                        // 0x8b4fb0, 0x8b50d0
    auto& info=*static_cast<SDecalInfo*>(p);
    archive_fields::Field(*a,info.mPosition);
    archive_fields::Field(*a,info.mSize);
    archive_fields::Field(*a,info.mRotation);
    for (auto& texture:info.mTextures) Text(*a,texture);
    archive_fields::Value(*a,info.mLimitedVisibility);
    archive_fields::Value(*a,info.mLodParam);
    Expiry(*a,info.mExpires);
    Text(*a,info.mType);
    Id(*a,info.mId);
    Id(*a,info.mArmy);
    // The stream ends here. Existing sort order survives an in-place load.
}
} // namespace

void DECAL_RegisterInfoArchive() {
    MATH_RegisterReflection();
    static BlueprintType<SDecalInfo> type("SDecalInfo",".?AUSDecalInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<SDecalInfo> fields(Fields<ReadArchive>,Fields<WriteArchive>);
    RTYPE_RegisterList<SDecalInfo>(                                           // 0x1081430
        ".?AV?$list@USDecalInfo@Moho@@V?$allocator@USDecalInfo@Moho@@@std@@@std@@");
}
} // namespace Moho

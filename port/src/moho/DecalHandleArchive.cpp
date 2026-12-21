#include "DecalHandleArchive.h"
#include "ArchiveFields.h"
#include "DecalBuffer.h"
#include "DecalInfoArchive.h"

namespace Moho {
using namespace gpg;
namespace {
template<class A> void Fields(A* a,void* p,int,RRef*) {                        // 0x8b6c70, 0x8b6d10
    auto& handle=*static_cast<CDecalHandle*>(p);
    archive_fields::Field(*a,static_cast<CScriptObject&>(handle));
    archive_fields::Field(*a,handle.mInfo);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadUInt(&handle.mVisible);
    else a->WriteUInt(handle.mVisible);
    archive_fields::Value(*a,handle.mCreatedAt);
    // Publication belongs to the current receiver and is not archived.
}
} // namespace

void DECAL_RegisterHandleArchive() {
    DECAL_RegisterInfoArchive();
    CDecalHandle::RegisterReflection();
    RPointerType<CDecalHandle>::Get();                                         // 0x8b64d0
    static SerSaveLoadHelper<CDecalHandle> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho

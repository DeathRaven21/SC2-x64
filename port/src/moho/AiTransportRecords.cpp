#include "AiTransportRecords.h"
#include "Unit.h"
#include "AiTransportImpl.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "CoordsReflect.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using Attachment=CAiTransportImpl::Attachment;
using Bone=CAiTransportImpl::Bone;

// The signed runtime indices use the unsigned primitive in this archive.
void Index(ReadArchive& a,int& dst) {
    unsigned value;
    a.ReadUInt(&value);
    dst=static_cast<int>(value);
}
void Index(WriteArchive& a,int value) { a.WriteUInt(static_cast<unsigned>(value)); }

template<class Archive>
void Reservation(Archive* a,void* object,int,RRef*) {                          // 0x6ab6a0, 0x6ab700
    auto& r=*static_cast<Attachment*>(object);
    Index(*a,r.index);
    Index(*a,r.childBone);
    Field<WeakPtr<Unit>>(*a,r.unit);
}

template<class Archive>
void Point(Archive* a,void* object,int,RRef*) {                                // 0x6ab770, 0x6ab7d0
    auto& p=*static_cast<Bone*>(object);
    Index(*a,p.index);
    Field(*a,p.position);
    Value(*a,p.value);
}

template<class Archive>
void Pickup(Archive* a,void* object,int,RRef*) {                               // 0x6ab840, 0x6ab930
    auto& s=*static_cast<STransportPickUpInfo*>(object);
    Field(*a,s.mLoadCenter);
    Field(*a,s.mLoadPose.rotation);
    Field(*a,s.mLoadPose.position);
    Field(*a,s.mPending);
    Value(*a,s.mPendingActive);
}
} // namespace

void TRANSPORT_RegisterRecords() {
    ENTITYSET_RegisterReflection();
    COORDS_RegisterReflection();
    static BlueprintType<Attachment> reservation("SAiReservedTransportBone",".?AUSAiReservedTransportBone@Moho@@",nullptr);
    static SerSaveLoadHelper<Attachment> attachment(Reservation<ReadArchive>,Reservation<WriteArchive>);
    static BlueprintType<Bone> point("SAttachPoint",".?AUSAttachPoint@Moho@@",nullptr);
    static SerSaveLoadHelper<Bone> bone(Point<ReadArchive>,Point<WriteArchive>);
    static BlueprintType<STransportPickUpInfo> pickup("STransportPickUpInfo",".?AUSTransportPickUpInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<STransportPickUpInfo> fields(Pickup<ReadArchive>,Pickup<WriteArchive>);
}
} // namespace Moho

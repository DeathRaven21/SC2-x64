#include "EntityRecords.h"
#include "BlueprintType.h"
#include "Entity.h"
#include "EntitySet.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;

void LoadAttachment(ReadArchive* a,void* p,int,RRef*) {                      // 0x766240
    auto& v=*static_cast<SEntAttachInfo*>(p);
    RRef parent{},offset{};
    a->Read(RTYPE_Of<WeakPtr<Entity>>(),static_cast<WeakPtr<Entity>*>(&v.mParent),&parent);
    a->ReadInt(&v.mParentBone);
    a->ReadInt(&v.mBone);
    a->Read(RTYPE_Of<VTransform>(),&v.mOffset,&offset);
}
void SaveAttachment(WriteArchive* a,void* p,int,RRef*) {                     // 0x7662e0
    auto& v=*static_cast<SEntAttachInfo*>(p);
    RRef parent{},offset{};
    a->Write(RTYPE_Of<WeakPtr<Entity>>(),static_cast<WeakPtr<Entity>*>(&v.mParent),&parent);
    a->WriteInt(v.mParentBone);
    a->WriteInt(v.mBone);
    a->Write(RTYPE_Of<VTransform>(),&v.mOffset,&offset);
}
void LoadHistory(ReadArchive* a,void* p,int,RRef*) {                         // 0x766380
    auto& v=*static_cast<PositionHistory*>(p);
    for (auto& pose:v.poses) {
        RRef owner{};
        a->Read(RTYPE_Of<VTransform>(),&pose,&owner);
    }
    int index;
    a->ReadInt(&index);
    v.index=unsigned(index);
}
void SaveHistory(WriteArchive* a,void* p,int,RRef*) {                        // 0x766430
    auto& v=*static_cast<PositionHistory*>(p);
    for (auto& pose:v.poses) {
        RRef owner{};
        a->Write(RTYPE_Of<VTransform>(),&pose,&owner);
    }
    a->WriteInt(int(v.index));
}
} // namespace

void ENTITY_RegisterRecords() {
    Entity::RegisterReflection();
    static BlueprintType<SEntAttachInfo> attachment("SEntAttachInfo",".?AUSEntAttachInfo@Moho@@",nullptr);
    static BlueprintType<PositionHistory> history("PositionHistory",".?AUPositionHistory@Moho@@",
        [](BlueprintType<PositionHistory>& type){ type.Copyable(); });         // 0x75ca00
    static gpg::SerSaveLoadHelper<SEntAttachInfo> attSer(LoadAttachment,SaveAttachment);
    static gpg::SerSaveLoadHelper<PositionHistory> historySer(LoadHistory,SaveHistory);
    gpg::RPointerType<Entity>::Get();
    gpg::RTYPE_RegisterVector<Entity*>(                                      // 0x767520
        ".?AV?$vector@PAVEntity@Moho@@V?$allocator@PAVEntity@Moho@@@std@@@std@@");
}
} // namespace Moho

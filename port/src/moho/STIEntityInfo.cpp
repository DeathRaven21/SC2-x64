#include "STIEntityInfo.h"
#include "BlueprintType.h"
#include "EntityBlueprint.h"
#include "MeshBlueprint.h"
#include "ScaResource.h"
#include "../gpg/FloatMath.h"
#include "gpg/RSharedPointerType.h"

namespace Moho {
namespace {
using namespace gpg;

template<class T> ReadArchive& ReadBlueprint(ReadArchive& a,T*& p,RRef* owner) {
    auto* info=a.ReadPointer(owner);
    if (info->mObj)
        p=static_cast<T*>(REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<T>()).mObj);
    else p=nullptr;
    return a;
}

void Load(ReadArchive* a,SSTIEntityConstantData& v) {                         // 0x60f7e0
    RRef id{},bp{};
    a->Read(RTYPE_Of<EntId>(),&v.mEntity,&id);
    ReadEntityPointer(*a,v.mBlueprint,&bp);
    a->ReadUInt(&v.mUnknown08);
    a->ReadBool(&v.mUnknown0C);
}
void Save(WriteArchive* a,SSTIEntityConstantData& v) {                        // 0x60f860
    RRef id{},bp{};
    a->Write(RTYPE_Of<EntId>(),&v.mEntity,&id);
    WriteEntityPointer(*a,v.mBlueprint,&bp);
    a->WriteUInt(v.mUnknown08);
    a->WriteBool(v.mUnknown0C);
}

void Load(ReadArchive* a,SSTIEntityAttachInfo& v) {                           // 0x608f80, 0x60f900
    RRef owner{};
    a->Read(RTYPE_Of<EntId>(),&v.mEntity,&owner);
}
void Save(WriteArchive* a,SSTIEntityAttachInfo& v) {                          // 0x60f940
    RRef owner{};
    a->Write(RTYPE_Of<EntId>(),&v.mEntity,&owner);
}

// The transform is first after the mesh in memory but follows both words
// and both scalar values in the archive.
void Load(ReadArchive* a,SSTIEntityOrnamentInfo& v) {                         // 0x60f990
    RRef mesh{},pose{};
    ReadMeshPointer(*a,v.mMesh,&mesh);
    a->ReadUInt(&v.mId);
    a->ReadUInt(&v.mBone);
    a->ReadFloat(&v.mScale);
    a->ReadFloat(&v.mUnknown2C);
    a->Read(RTYPE_Of<VTransform>(),&v.mTransform,&pose);
    a->ReadBool(&v.mUnknown30);
    a->ReadBool(&v.mUnknown31);
}
void Save(WriteArchive* a,SSTIEntityOrnamentInfo& v) {                        // 0x60fa40
    RRef mesh{},pose{};
    WriteMeshPointer(*a,v.mMesh,&mesh);
    a->WriteUInt(v.mId);
    a->WriteUInt(v.mBone);
    a->WriteFloat(LoadX87(v.mScale));
    a->WriteFloat(LoadX87(v.mUnknown2C));
    a->Write(RTYPE_Of<VTransform>(),&v.mTransform,&pose);
    a->WriteBool(v.mUnknown30);
    a->WriteBool(v.mUnknown31);
}

void Load(ReadArchive* a,SSTIUVManipulatorInfo& v) {                          // 0x60fb10
    for (auto& x:v.mValues) a->ReadFloat(&x);
    a->ReadUInt(&v.mUnknown18);
}
void Save(WriteArchive* a,SSTIUVManipulatorInfo& v) {                         // 0x60fb80
    for (float x:v.mValues) a->WriteFloat(LoadX87(x));
    a->WriteUInt(v.mUnknown18);
}

void Load(ReadArchive* a,SSTIUserThreadAnimationInfo& v) {                    // 0x60fc00
    RRef owner{};
    SER_ReadShared(*a,v.mAnimation,&owner);                                   // 0x6110a0
    a->ReadUInt(&v.mId);
    a->ReadUInt(&v.mStartTick);
    a->ReadFloat(&v.mRate);
    a->ReadBool(&v.mLooping);
}
void Save(WriteArchive* a,SSTIUserThreadAnimationInfo& v) {                   // 0x60fc60
    RRef owner{};
    SER_WriteShared(*a,v.mAnimation,&owner);                                  // 0x6115a0
    a->WriteUInt(v.mId);
    a->WriteUInt(v.mStartTick);
    a->WriteFloat(LoadX87(v.mRate));
    a->WriteBool(v.mLooping);
}

void Load(ReadArchive* a,EntityAttributes& v) {                               // 0x60d6d0
    for (auto& word:v.mWords) a->ReadUInt(&word);
}
void Save(WriteArchive* a,EntityAttributes& v) {                              // 0x60d750
    for (auto word:v.mWords) a->WriteUInt(word);
}

template<class T> void Record(const char* name,const char* descriptor) {
    static BlueprintType<T> type(name,descriptor,nullptr);
    static SerSaveLoadHelper<T> serializer(
        [](ReadArchive* a,void* p,int,RRef*) { Load(a,*static_cast<T*>(p)); },
        [](WriteArchive* a,void* p,int,RRef*) { Save(a,*static_cast<T*>(p)); });
}
} // namespace

gpg::ReadArchive& ReadEntityPointer(gpg::ReadArchive& a,REntityBlueprint*& p,gpg::RRef* owner) {
    return ReadBlueprint(a,p,owner);
}
gpg::WriteArchive& WriteEntityPointer(gpg::WriteArchive& a,REntityBlueprint* p,gpg::RRef* owner) {
    a.WritePointer(gpg::REF_MakeDynamic(p),gpg::kTrackUnowned,owner);            // 0x605110
    return a;
}
gpg::ReadArchive& ReadMeshPointer(gpg::ReadArchive& a,RMeshBlueprint*& p,gpg::RRef* owner) {
    return ReadBlueprint(a,p,owner);
}
gpg::WriteArchive& WriteMeshPointer(gpg::WriteArchive& a,RMeshBlueprint* p,gpg::RRef* owner) {
    a.WritePointer(gpg::REF_MakeDynamic(p),gpg::kTrackUnowned,owner);            // 0x5726b0
    return a;
}

void STI_RegisterEntityInfo() {
    STI_RegisterStates();
    TRANSFORM_RegisterReflection();
    ENTITY_RegisterBlueprintReflection();
    MESH_RegisterReflection();
    SCA_RegisterReflection();
    Record<SSTIEntityConstantData>("SSTIEntityConstantData",".?AUSSTIEntityConstantData@Moho@@");
    Record<SSTIEntityAttachInfo>("SSTIEntityAttachInfo",".?AUSSTIEntityAttachInfo@Moho@@");
    Record<SSTIEntityOrnamentInfo>("SSTIEntityOrnamentInfo",".?AUSSTIEntityOrnamentInfo@Moho@@");
    Record<SSTIUVManipulatorInfo>("SSTIUVManipulatorInfo",".?AUSSTIUVManipulatorInfo@Moho@@");
    Record<SSTIUserThreadAnimationInfo>("SSTIUserThreadAnimationInfo",".?AUSSTIUserThreadAnimationInfo@Moho@@");
    Record<EntityAttributes>("EntityAttributes",".?AUEntityAttributes@Moho@@");
}
} // namespace Moho

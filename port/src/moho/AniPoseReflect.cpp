#include "AniPose.h"
#include "AnimControl.h"
#include "ScmResource.h"
#include "../gpg/FloatMath.h"
#include "gpg/RFastVectorType.h"
#include "gpg/RSharedPointerType.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;

void LoadInterp(ReadArchive* a,void* p,int,RRef*) {                           // 0x5ec800, 0x5fa910
    auto& v=*static_cast<SAnimInterp*>(p);
    for (int i=0;i<2;++i) {
        a->ReadFloat(&v.mTime[i]);
        a->ReadFloat(&v.mWeight[i]);
    }
    RRef owner{};
    SER_ReadShared(*a,v.mControl,&owner);
    a->ReadInt(&v.mId);
}
void SaveInterp(WriteArchive* a,void* p,int,RRef*) {                          // 0x5ec820, 0x5fa980
    auto& v=*static_cast<SAnimInterp*>(p);
    for (int i=0;i<2;++i) {
        a->WriteFloat(LoadX87(v.mTime[i]));
        a->WriteFloat(LoadX87(v.mWeight[i]));
    }
    RRef owner{};
    SER_WriteShared(*a,v.mControl,&owner);
    a->WriteInt(v.mId);
}

void LoadUser(ReadArchive* a,void* p,int,RRef*) {                             // 0x5eca10, 0x5faa00
    auto& v=*static_cast<SUserThreadAnim*>(p);
    a->ReadFloat(&v.mTime);
    a->ReadFloat(&v.mRate);
    a->ReadFloat(&v.mStartTick);
    RRef owner{};
    SER_ReadShared(*a,v.mControl,&owner);
    a->ReadInt(&v.mId);
}
void SaveUser(WriteArchive* a,void* p,int,RRef*) {                            // 0x5eca20, 0x5faa60
    auto& v=*static_cast<SUserThreadAnim*>(p);
    a->WriteFloat(LoadX87(v.mTime));
    a->WriteFloat(LoadX87(v.mRate));
    a->WriteFloat(LoadX87(v.mStartTick));
    RRef owner{};
    SER_WriteShared(*a,v.mControl,&owner);
    a->WriteInt(v.mId);
}

void LoadBone(ReadArchive* a,void* p,int,RRef*) {                             // 0x5f1500, 0x5fb420
    auto& b=*static_cast<CAniPoseBone*>(p);
    RRef owner{};
    a->ReadUChar(&b.mFlags);
    a->Read(RTYPE_Of<VTransform>(),&b.mLocal,&owner);
    a->Read(RTYPE_Of<VTransform>(),&b.mOffset,&owner);
    b.mFlags|=CAniPoseBone::Dirty;
}
void SaveBone(WriteArchive* a,void* p,int,RRef*) {                            // 0x5f1510, 0x5fb4b0
    auto& b=*static_cast<CAniPoseBone*>(p);
    RRef owner{};
    a->WriteUChar(b.mFlags);
    a->Write(RTYPE_Of<VTransform>(),&b.mLocal,&owner);
    a->Write(RTYPE_Of<VTransform>(),&b.mOffset,&owner);
}

void LoadPose(ReadArchive* a,void* p,int,RRef*) {                             // 0x5f0db0, 0x5fb020
    auto& pose=*static_cast<CAniPose*>(p);
    RRef owner{};
    SER_ReadShared(*a,pose.mMesh,&owner);
    a->ReadFloat(&pose.mScale);
    a->Read(RTYPE_Of<VTransform>(),&pose.mTransform,&owner);
    a->Read(RTYPE_Of<std::vector<CAniPoseBone>>(),&pose.mBones,&owner);
    int count=0;
    a->ReadInt(&count);
    pose.Rebind(count);
    a->ReadFloat(&pose.mBoundingRadius);
    a->Read(RTYPE_Of<AnimControls>(),&pose.mControls,&owner);
    a->Read(RTYPE_Of<AnimControls>(),&pose.mUserControls,&owner);
    a->Read(RTYPE_Of<std::vector<SAnimInterp>>(),&pose.mInterp,&owner);
    a->Read(RTYPE_Of<std::vector<SUserThreadAnim>>(),&pose.mUserAnims,&owner);
}
void SavePose(WriteArchive* a,void* p,int,RRef*) {                            // 0x5f0dc0, 0x5fb260
    auto& pose=*static_cast<CAniPose*>(p);
    RRef owner{};
    SER_WriteShared(*a,pose.mMesh,&owner);
    a->WriteFloat(LoadX87(pose.mScale));
    a->Write(RTYPE_Of<VTransform>(),&pose.mTransform,&owner);
    a->Write(RTYPE_Of<std::vector<CAniPoseBone>>(),&pose.mBones,&owner);
    a->WriteInt(pose.mBoneCount);
    a->WriteFloat(LoadX87(pose.mBoundingRadius));
    a->Write(RTYPE_Of<AnimControls>(),&pose.mControls,&owner);
    a->Write(RTYPE_Of<AnimControls>(),&pose.mUserControls,&owner);
    a->Write(RTYPE_Of<std::vector<SAnimInterp>>(),&pose.mInterp,&owner);
    a->Write(RTYPE_Of<std::vector<SUserThreadAnim>>(),&pose.mUserAnims,&owner);
}
} // namespace

void ANIPOSE_RegisterReflection() {
    ANIPOSE_RegisterTypes();
    TRANSFORM_RegisterReflection();
    ANIMCONTROL_RegisterReflection();
    static SerSaveLoadHelper<SAnimInterp> interp(LoadInterp,SaveInterp);
    static SerSaveLoadHelper<SUserThreadAnim> user(LoadUser,SaveUser);
    static SerSaveLoadHelper<CAniPose> pose(LoadPose,SavePose);
    static SerSaveLoadHelper<CAniPoseBone> bone(LoadBone,SaveBone);

    RTYPE_RegisterVector<std::shared_ptr<AnimControl>>(                         // 0x5f7d70
        ".?AV?$vector@V?$shared_ptr@VAnimControl@Moho@@@boost@@"
        "V?$allocator@V?$shared_ptr@VAnimControl@Moho@@@boost@@@std@@@std@@");
    RTYPE_RegisterVector<SAnimInterp>(                                        // 0x5f7de0
        ".?AV?$vector@USAnimInterp@Moho@@V?$allocator@USAnimInterp@Moho@@@std@@@std@@");
    RTYPE_RegisterVector<SUserThreadAnim>(                                    // 0x5f7e50
        ".?AV?$vector@USUserThreadAnim@Moho@@V?$allocator@USUserThreadAnim@Moho@@@std@@@std@@");
    RTYPE_RegisterVector<CAniPoseBone>(                                       // 0x5f7ec0
        ".?AV?$vector@VCAniPoseBone@Moho@@V?$allocator@VCAniPoseBone@Moho@@@std@@@std@@");
    RTYPE_RegisterFastVector<CAniPoseBone>(".?AV?$fastvector@VCAniPoseBone@Moho@@@gpg@@");
}
} // namespace Moho

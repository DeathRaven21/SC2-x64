#include "TextureScroller.h"
#include "BlueprintType.h"
#include "SerializedEnum.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;

void LoadScroller(ReadArchive* a,void* p,int,RRef*) {                         // 0x8af170
    auto& s=*static_cast<SScroller*>(p);
    RRef type{},channel{};
    a->Read(RTYPE_Of<EScrollType>(),&s.mType,&type);
    a->ReadUInt(&s.mIndex);
    a->Read(RTYPE_Of<EUVRType>(),&s.mAxis,&channel);
    a->ReadFloat(&s.mValue);
    a->ReadFloat(&s.mInterval);
    a->ReadFloat(&s.mOtherValue);
    a->ReadFloat(&s.mOtherInterval);
    a->ReadFloat(&s.mOffset);
    a->ReadFloat(&s.mScale);
    a->ReadBool(&s.mActive);
    a->ReadInt(&s.mTicks);
}
void SaveScroller(WriteArchive* a,void* p,int,RRef*) {                        // 0x8af260
    auto& s=*static_cast<SScroller*>(p);
    RRef type{},channel{};
    a->Write(RTYPE_Of<EScrollType>(),&s.mType,&type);
    a->WriteUInt(s.mIndex);
    a->Write(RTYPE_Of<EUVRType>(),&s.mAxis,&channel);
    a->WriteFloat(s.mValue);
    a->WriteFloat(s.mInterval);
    a->WriteFloat(s.mOtherValue);
    a->WriteFloat(s.mOtherInterval);
    a->WriteFloat(s.mOffset);
    a->WriteFloat(s.mScale);
    a->WriteBool(s.mActive);
    a->WriteInt(s.mTicks);
}

void LoadController(ReadArchive* a,void* p,int,RRef*) {                       // 0x8aff30
    auto& t=*static_cast<CTextureScroller*>(p);
    RRef ref{},records{};
    auto* obj=a->ReadPointer(&ref);
    t.mEntity=obj->mObj ? static_cast<Entity*>(REF_UpcastStatic({obj->mObj,obj->mType},RTYPE_Of<Entity>()).mObj)
                        : nullptr;
    a->Read(RTYPE_Of<std::vector<SScroller>>(),&t.mScrollers,&records);
}
void SaveController(WriteArchive* a,void* p,int,RRef*) {                      // 0x8aff90
    auto& t=*static_cast<CTextureScroller*>(p);
    RRef ref{},records{};
    a->WritePointer(REF_MakeDynamic(t.mEntity),kTrackUnowned,&ref);
    a->Write(RTYPE_Of<std::vector<SScroller>>(),&t.mScrollers,&records);
}
} // namespace

void TEXTURE_RegisterScroller() {
    Entity::RegisterReflection();
    static const REnumValue types[]={{0,"SCROLLTYPE_None"},{1,"SCROLLTYPE_PingPong"},
                                    {2,"SCROLLTYPE_Manual"},{3,"SCROLLTYPE_MotionDerived"}};
    static const REnumValue axes[]={{0,"UVR_None"},{1,"UVR_U"},{2,"UVR_V"},{3,"UVR_R"}};
    detail::RegisterSerializedEnum<EScrollType>("EScrollType",".?AW4EScrollType@Moho@@","SCROLLTYPE_",types,4);
    detail::RegisterSerializedEnum<EUVRType>("EUVRType",".?AW4EUVRType@Moho@@","UVR_",axes,4);
    static BlueprintType<SScroller> record("SScroller",".?AUSScroller@Moho@@",nullptr);
    static BlueprintType<CTextureScroller> controller("CTextureScroller",".?AVCTextureScroller@Moho@@",
        [](auto& t){ t.Defaults(); });
    static SerSaveLoadHelper<SScroller> item(LoadScroller,SaveScroller);
    static SerSaveLoadHelper<CTextureScroller> owner(LoadController,SaveController);
    RTYPE_RegisterVector<SScroller>(".?AV?$vector@USScroller@Moho@@V?$allocator@USScroller@Moho@@@std@@@std@@");
}
} // namespace Moho

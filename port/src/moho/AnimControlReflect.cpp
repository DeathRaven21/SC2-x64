#include "AnimControl.h"
#include "BlueprintType.h"
#include "ScaResource.h"
#include "ScmFactory.h"
#include "SerializedEnum.h"
#include "../gpg/FloatMath.h"
#include "gpg/RSharedPointerType.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;

void Define(BlueprintType<AnimControl>& type) {                              // 0xb31130
    type.Copyable(); // 0x5fb950, 0xb329f0, 0xb32b00
}

void LoadSample(ReadArchive* a,void* p,int,RRef*) {                           // 0xb30fc0
    auto& s=*static_cast<AnimSampleContext*>(p);
    a->ReadFloat(&s.mFraction);
    a->ReadFloat(&s.mComplement);
    a->ReadBool(&s.mValid);
}
void SaveSample(WriteArchive* a,void* p,int,RRef*) {                          // 0xb31000
    auto& s=*static_cast<AnimSampleContext*>(p);
    a->WriteFloat(LoadX87(s.mFraction));
    a->WriteFloat(LoadX87(s.mComplement));
    a->WriteBool(s.mValid);
}

void LoadFade(ReadArchive* a,void* p,int,RRef*) {                             // 0xb34430, 0xb34740
    auto& f=*static_cast<AnimFade*>(p);
    a->ReadFloat(&f.mValue);
    a->ReadFloat(&f.mElapsed);
    a->ReadFloat(&f.mDuration);
    a->ReadFloat(&f.mStart);
    a->ReadFloat(&f.mTarget);
    a->ReadFloat(&f.mPrevious);
    a->ReadInt(&f.mZeroTicks);
}
void SaveFade(WriteArchive* a,void* p,int,RRef*) {                            // 0xb34440, 0xb347b0
    auto& f=*static_cast<AnimFade*>(p);
    a->WriteFloat(LoadX87(f.mValue));
    a->WriteFloat(LoadX87(f.mElapsed));
    a->WriteFloat(LoadX87(f.mDuration));
    a->WriteFloat(LoadX87(f.mStart));
    a->WriteFloat(LoadX87(f.mTarget));
    a->WriteFloat(LoadX87(f.mPrevious));
    a->WriteInt(f.mZeroTicks);
}

void LoadControl(ReadArchive* a,void* p,int,RRef*) {                          // 0xb31370, 0xb33c50
    auto& c=*static_cast<AnimControl*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<AnimFade>(),&c.mFade,&owner);
    SER_ReadShared(*a,c.mAnimation,&owner);
    SER_ReadShared(*a,c.mMesh,&owner);
    a->ReadFloat(&c.mSampleTime);
    a->ReadFloat(&c.mTime);
    a->ReadFloat(&c.mPreviousTime);
    a->ReadFloat(&c.mUnknown38);
    a->ReadFloat(&c.mRate);
    a->Read(RTYPE_Of<std::vector<int>>(),&c.mUnknown40,&owner);
    a->Read(RTYPE_Of<std::vector<int>>(),&c.mBoneMap,&owner);
    a->Read(RTYPE_Of<EAnimSampleMode>(),&c.mMode,&owner);
    a->ReadInt(&c.mId);
    a->ReadBool(&c.mUsePreviousTime);
    a->ReadBool(&c.mUnknown69);
    a->Read(RTYPE_Of<AnimSampleContext>(),&c.mSample,&owner);
    // The archive omits the two frame pointers. Rebuild their indices from
    // the clip without disturbing either archived weight or the valid flag.
    if (c.mSample.mValid) {
        AnimSampleContext context;
        bool ok=c.Context(context);
        c.mSample.mFirstFrame=ok ? context.mFirstFrame : ~0u;
        c.mSample.mSecondFrame=ok ? context.mSecondFrame : ~0u;
    }
}
void SaveControl(WriteArchive* a,void* p,int,RRef*) {                         // 0xb31380, 0xb33e00
    auto& c=*static_cast<AnimControl*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<AnimFade>(),&c.mFade,&owner);
    SER_WriteShared(*a,c.mAnimation,&owner);
    SER_WriteShared(*a,c.mMesh,&owner);
    a->WriteFloat(LoadX87(c.mSampleTime));
    a->WriteFloat(LoadX87(c.mTime));
    a->WriteFloat(LoadX87(c.mPreviousTime));
    a->WriteFloat(LoadX87(c.mUnknown38));
    a->WriteFloat(LoadX87(c.mRate));
    a->Write(RTYPE_Of<std::vector<int>>(),&c.mUnknown40,&owner);
    a->Write(RTYPE_Of<std::vector<int>>(),&c.mBoneMap,&owner);
    a->Write(RTYPE_Of<EAnimSampleMode>(),&c.mMode,&owner);
    a->WriteInt(c.mId);
    a->WriteBool(c.mUsePreviousTime);
    a->WriteBool(c.mUnknown69);
    a->Write(RTYPE_Of<AnimSampleContext>(),&c.mSample,&owner);
}
} // namespace

void ANIMCONTROL_RegisterReflection() {
    SCM_RegisterReflection();
    SCA_RegisterReflection();
    RTYPE_RegisterIntVector();
    static BlueprintType<AnimSampleContext> sample("AnimSampleContext",".?AUAnimSampleContext@Moho@@",
                                                   [](auto& t) { t.Defaults(); });
    static SerSaveLoadHelper<AnimSampleContext> sampleSer(LoadSample,SaveSample);
    static BlueprintType<AnimControl> control("AnimControl",".?AVAnimControl@Moho@@",Define);
    detail::RegisterSerializedEnum<EAnimSampleMode>("EAnimSampleMode",".?AW4EAnimSampleMode@Moho@@");
    static SerSaveLoadHelper<AnimControl> controlSer(LoadControl,SaveControl);
    static BlueprintType<AnimFade> fade("AnimFade",".?AVAnimFade@Moho@@",nullptr);
    static SerSaveLoadHelper<AnimFade> fadeSer(LoadFade,SaveFade);
    RTYPE_RegisterSharedPointer<AnimControl>(".?AV?$shared_ptr@VAnimControl@Moho@@@boost@@");
}
} // namespace Moho

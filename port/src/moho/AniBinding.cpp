#include "AniBinding.h"
#include "AniPose.h"
#include "BlueprintType.h"
#include "BuilderArm.h"
#include "gpg/RFastVectorType.h"

namespace Moho {
namespace {
using namespace gpg;

void LoadBinding(ReadArchive* a,void* object,int version,RRef*) {               // 0x7148b0
    auto& binding=*static_cast<SAniManipBinding*>(object);
    if (version<2) {
        RRef owner{};
        auto* info=a->ReadPointer(&owner);
        if (info->mObj) REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<CAniPose>());
    }
    a->ReadInt(&binding.index);
    a->ReadUShort(&binding.flags);
    a->ReadShort(&binding.extra);
}
void SaveBinding(WriteArchive* a,void* object,int version,RRef*) {              // 0x714930
    auto& binding=*static_cast<SAniManipBinding*>(object);
    if (version<2) {
        RRef owner{};
        a->WritePointer(REF_MakeDynamic<CAniPose>(nullptr),kTrackUnowned,&owner);
    }
    a->WriteInt(binding.index);
    a->WriteUShort(binding.flags);
    a->WriteShort(binding.extra);
}
} // namespace

void ANIBINDING_RegisterReflection() {
    ANIPOSE_RegisterTypes();
    BUILDERARM_RegisterTypes();
    static BlueprintType<SAniManipBinding> binding("SAniManipBinding",".?AUSAniManipBinding@Moho@@",
        [](auto& t) { t.mVersion=2; });
    static SerSaveLoadHelper<SAniManipBinding> fields(LoadBinding,SaveBinding);
    RTYPE_RegisterFastVector<SAniManipBinding>(".?AV?$fastvector@USAniManipBinding@Moho@@@gpg@@");
    RPointerType<IAniManipulator>::Get();
}
} // namespace Moho

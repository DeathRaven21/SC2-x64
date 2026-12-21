#include "AiPersonalityArchive.h"
#include "AiPersonality.h"
#include "ArchiveFields.h"
#include "SimReflect.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class Archive> void Pair(Archive* a,void* p,int,RRef*) {             // 0x672850, 0x672880
    auto& item=*static_cast<SValuePair*>(p);
    Value(*a,item.first);
    Value(*a,item.second);
}

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {              // 0x672b20
    out->SetUnowned(REF_MakeDynamic(new CAiPersonality),0);
}

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {           // 0x675f00, 0x6765d0
    auto& profile=*static_cast<CAiPersonality*>(p);
    Field(*a,static_cast<CScriptObject&>(profile));
    RRef sim{};
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        ReadSim(*a,profile.mSim,&sim);
        a->ReadString(&profile.mPersonalityName);
        a->ReadString(&profile.mChatPersonality);
    } else {
        WriteSim(*a,profile.mSim,&sim);
        a->WriteString(profile.mPersonalityName);
        a->WriteString(profile.mChatPersonality);
    }
    for (auto& item:profile.mPreferences) Field(*a,item);
    Field(*a,profile.mFavouriteStructures);
    for (auto& item:profile.mUnitEmphasis) Field(*a,item);
    Field(*a,profile.mFavouriteUnits);
    for (auto& item:profile.mBehaviour) Field(*a,item);
    Value(*a,profile.mWeight);
}
} // namespace

void PERSONALITY_RegisterArchive() {
    CAiPersonality::RegisterReflection();
    SIM_RegisterReflection();
    RTYPE_RegisterStringVector();
    static SerSaveLoadHelper<SValuePair> pairs(Pair<ReadArchive>,Pair<WriteArchive>);
    static SerConstructHelper<CAiPersonality> create(
        Construct,[](void* p){delete static_cast<CAiPersonality*>(p);});
    static SerSaveLoadHelper<CAiPersonality> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
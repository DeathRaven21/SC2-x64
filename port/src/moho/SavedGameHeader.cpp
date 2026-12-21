#include "SavedGameHeader.h"
#include "BlueprintType.h"
#include "LaunchInfo.h"
#include "gpg/RSharedPointerType.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;

void ReadArmy(ReadArchive* a,void* p,int,RRef*) {                            // 0xa772e0
    a->ReadString(&static_cast<SSavedGameArmyInfo*>(p)->mName);
}
void WriteArmy(WriteArchive* a,void* p,int,RRef*) {                          // 0xa77300
    a->WriteString(static_cast<SSavedGameArmyInfo*>(p)->mName);
}

void ReadHeader(ReadArchive* a,void* p,int,RRef*) {                          // 0xa7c870
    auto& h=*static_cast<SSavedGameHeader*>(p);
    a->ReadInt(&h.mFileVersion);
    a->ReadString(&h.mSessionName);
    a->ReadInt(&h.mFocusArmy);
    RRef armies{},launch{};
    a->Read(RTYPE_Of<decltype(h.mArmies)>(),&h.mArmies,&armies);
    a->ReadString(&h.mScenarioInfo);
    SER_ReadShared(*a,h.mLaunch,&launch);
}
void WriteHeader(WriteArchive* a,void* p,int,RRef*) {                        // 0xa7c900
    auto& h=*static_cast<SSavedGameHeader*>(p);
    a->WriteInt(h.mFileVersion);
    a->WriteString(h.mSessionName);
    a->WriteInt(h.mFocusArmy);
    RRef armies{},launch{};
    a->Write(RTYPE_Of<decltype(h.mArmies)>(),&h.mArmies,&armies);
    a->WriteString(h.mScenarioInfo);
    SER_WriteShared(*a,h.mLaunch,&launch);
}
} // namespace

void SESSION_RegisterSavedGameHeader() {
    LAUNCH_RegisterReflection();
    static BlueprintType<SSavedGameArmyInfo> army(                            // 0xa771b0
        "SSavedGameArmyInfo",".?AUSSavedGameArmyInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<SSavedGameArmyInfo> names(ReadArmy,WriteArmy);
    static BlueprintType<SSavedGameHeader> header(                            // 0xa773b0
        "SSavedGameHeader",".?AUSSavedGameHeader@Moho@@",[](auto& t) { t.mVersion=3; });
    static SerSaveLoadHelper<SSavedGameHeader> fields(ReadHeader,WriteHeader);
    RTYPE_RegisterVector<SSavedGameArmyInfo>(
        ".?AV?$vector@USSavedGameArmyInfo@Moho@@V?$allocator@USSavedGameArmyInfo@Moho@@@std@@@std@@");
}
} // namespace Moho

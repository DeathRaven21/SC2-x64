#include "SpecialDirectories.h"
#include "LocalGameDirectories.h"
#include "SerializedEnum.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
const std::string saves="savegames";                                          // 0x108e850
const std::string campaignSave="SaveGame";                                    // 0x108e870
const std::string skirmishSave="SkirmishSaveGame";                            // 0x108e890
const std::string skirmishSaveDLC="SkirmishSaveGameDLC";                      // 0x108e8b0
const std::string replays="replays";                                          // 0x108e8f0
const std::string replay="Replay";                                            // 0x108e910
const std::string replayDLC="ReplayDLC";                                      // 0x108e930
} // namespace

void SPECIAL_RegisterFileType() {                                              // 0xacbc00, 0xacbcc0
    static constexpr gpg::REnumValue names[]={
        {SFT_SaveGame,"SFT_SaveGame"},{SFT_Replay,"SFT_Replay"},{SFT_CampaignSave,"SFT_CampaignSave"}
    };
    static detail::SerializedEnumInfo type(typeid(ESpecialFileType),"ESpecialFileType",
        ".?AW4ESpecialFileType@Moho@@","SFT_",names,3);
}

bool SPECIAL_ParseFileType(const char* text,ESpecialFileType& value) {
    SPECIAL_RegisterFileType();
    auto ref=gpg::REF_MakeDynamic(&value);                                     // 0xa4a540
    return text && ref.mType->SetLexical(ref,text);
}

bool SpecialDirectories::DLCEnabled() const {
    if (!option) return false;
    auto enabled=option("DLCEnabled");
    if (!dlcAvailable || enabled.Type()==LUA_TNIL || !enabled.Push()) return false;
    bool result=LuaArgument(enabled.State(),-1).ToBoolean();
    LuaPop(enabled.State(),1);
    return result;
}

std::string SpecialDirectories::SaveGames(lua_State* L) const {
    return directories.Current(L)+saves+"\\";
}

std::string SpecialDirectories::SaveExtension(bool campaign) const {
    if (campaign) return CampaignExtension();
    return SkirmishExtension(DLCEnabled());
}

std::string SpecialDirectories::CampaignExtension() {
    return GamePathNames::Get().prefix+campaignSave;
}

std::string SpecialDirectories::SkirmishExtension(bool dlc) {
    return GamePathNames::Get().prefix+(dlc?skirmishSaveDLC:skirmishSave);
}

std::string SpecialDirectories::Replays(lua_State* L) const {
    return directories.Current(L)+replays+"\\";
}

std::string SpecialDirectories::ReplayExtension() const {
    return GamePathNames::Get().prefix+(DLCEnabled()?replayDLC:replay);
}
} // namespace Moho
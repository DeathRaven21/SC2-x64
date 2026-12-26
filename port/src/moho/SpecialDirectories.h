#pragma once
#include "LuaObject.h"
#include "UserDirectories.h"
#include <functional>

namespace Moho {
// Numeric value 2 works in the folder and path switches. The original
// enum metadata only supplies symbolic names for 0, 1 and 3.
enum ESpecialFileType : int { SFT_SaveGame=0,SFT_Replay=1,SFT_CampaignSave=3 };
void SPECIAL_RegisterFileType();
bool SPECIAL_ParseFileType(const char* text,ESpecialFileType&);

struct SpecialDirectories {
    UserDirectories& directories;
    std::function<LuaObject(const std::string&)> option;                       // user preferences +0x3c
    bool dlcAvailable=false;                                                  // 0x18f2341

    bool DLCEnabled() const;                                                   // 0xacbe10
    std::string SaveGames(lua_State*) const;                                   // 0xacbf30
    static std::string CampaignExtension();
    static std::string SkirmishExtension(bool dlc);
    std::string SaveExtension(bool campaign) const;                             // 0xacbfe0
    std::string Replays(lua_State*) const;                                     // 0xacc050
    std::string ReplayExtension() const;                                       // 0xacc100
};
} // namespace Moho
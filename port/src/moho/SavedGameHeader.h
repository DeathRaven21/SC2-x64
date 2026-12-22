#pragma once
#include "gpg/VectorSlot.h"
#include <memory>
#include <string>
#include <vector>

namespace Moho {
struct LaunchInfoBase;

struct SSavedGameArmyInfo {
    std::string mName;
};

struct SSavedGameHeader {
    // The file version assigned at 0xa78940 is independent of the reflected
    // record's version (3). These two integers have no x86 ctor defaults.
    static constexpr int CurrentFileVersion=22;
    int mFileVersion=CurrentFileVersion;
    std::string mSessionName;                                                  // +0x04
    int mFocusArmy=-1;                                                         // +0x20
    std::vector<SSavedGameArmyInfo> mArmies;                                  // +0x24
    std::string mScenarioInfo;                                                 // +0x34 LuaEncode
    std::shared_ptr<LaunchInfoBase> mLaunch;                                   // +0x50
};

void SESSION_RegisterSavedGameHeader();
} // namespace Moho

namespace gpg {
template<> inline constexpr std::size_t VectorSlotBytes<Moho::SSavedGameArmyInfo> = 28; // 0xa7b2f6
} // namespace gpg

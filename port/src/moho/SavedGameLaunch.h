#pragma once
#include "ClientManager.h"
#include "LaunchInfo.h"
#include "SavedGameFile.h"
#include <optional>

struct lua_State;

namespace Moho {

// The local session owns the client manager. Share the launch information
// with the simulation so the stream stays alive after the reader is gone.
struct SavedGameLaunch {
    std::string mName;                                                         // +0
    std::shared_ptr<LaunchInfoLoad> mInfo;                                      // +0x1c
    bool mFlag24=false,mFlag25=false,mFlag26=false;
    std::unique_ptr<IClientManager> mClients;                                  // +0x28
    std::optional<SavedGameManager> mManager;                                  // +0x2c factory inputs
    unsigned mLocalIndex=0;                                                    // +0x30

    std::shared_ptr<SSessionSaveData> Session() const {
        return std::static_pointer_cast<SSessionSaveData>(mInfo->mUnknownA0);
    }
};

// Call after Open(). The result owns the archive at the simulation section.
SavedGameLaunch PrepareSavedGameLaunch(SavedGameReader&,lua_State* userState);  // 0xa77d80
} // namespace Moho

#pragma once
#include "ClientManager.h"
#include "LaunchInfo.h"
#include "SessionPhase.h"
#include <memory>
#include <string>

class GameSessionManager;

namespace Moho {

// Common launch handed to the session state machine by new games, replays
// and saved games. The client manager is released before the launch data.
struct SessionLaunch {                                                        // 0xa73690
    std::string mName;
    std::shared_ptr<LaunchInfoBase> mInfo;                                    // +0x1c
    bool mFlag24=true,mReplay=false,mFlag26=false;
    std::unique_ptr<IClientManager> mClients;                                // +0x28
    std::shared_ptr<GameSessionManager> mManager;                              // +0x2c
    unsigned mLocalIndex=255;
};

class SessionLaunchQueue {
public:
    explicit SessionLaunchQueue(SessionPhase& phase) : mPhase(phase) {}
    void Begin(std::unique_ptr<SessionLaunch> session) {                       // 0xa82a20
        mPending=std::move(session);
        mPhase.phase=1;
    }
    SessionLaunch* Pending() const { return mPending.get(); }                  // 0xa82a80
    std::unique_ptr<SessionLaunch> Take() { return std::move(mPending); }
private:
    SessionPhase& mPhase;
    std::unique_ptr<SessionLaunch> mPending;                                  // 0x18f069c
};

} // namespace Moho

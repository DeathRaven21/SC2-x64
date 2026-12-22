#pragma once
#include "GSMLobby.h"
#include <functional>
#include <string>

namespace Moho {
// The shell supplies account data and provider calls for the active lobby.
// Host functions may synchronously signal a new event during this update.
struct GSMUpdateServices {
    std::function<std::string()> playerName;
    std::function<std::uint64_t()> userId;
    std::function<bool(bool,unsigned char,std::uint64_t,std::uint64_t)> acceptInvite;
    std::function<void()> invitationStarted;
    std::function<void(unsigned)> pendingPlayer;
    std::function<void(float)> updateProvider;
    std::function<void()> runCallbacks;
    std::function<void()> refreshProvider;
    std::function<void(unsigned)> established;
    bool platformAvailable=false;
    bool flag2E0=false;
    bool flag3C=false;
    std::function<void()> updateVoice;
    std::function<void(GameSessionManager&,float)> updateManager;
    std::function<bool()> isPlatformAvailable;
};

struct GSMConnection::PollState {
    GSMLobby::Invitation invitation;
    bool inviteQueued=false;                                                  // +0x225
    bool notifyInvitation=false;                                              // +0x15
};
} // namespace Moho

#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "GSMConnection.h"
#include "SessionLaunch.h"
#include "UIDialog.h"
#include "UserFrameServices.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
constexpr float responseTime=30.95f;
}

void SCGameSessionManager::DefaultHook70(const GSMBet& request) {
    std::lock_guard lock(mMutex);
    mGame.mUnknownC0=request.rounds;
    mBetTime=responseTime;
    mBetHidden=false;
}

void SCGameSessionManager::DefaultHook74(const GSMBet& request) {
    std::lock_guard lock(mMutex);
    mGame.mUnknownC0=request.rounds;
}

void SCGameSessionManager::Waiting(const GSMBet& bet,unsigned local) {
    if (mBetHidden) return;
    auto& services=*mHost.services;
    if (bet.target==local) {
        if (bet.state!=4 || !services.challenge) return;
        for (const auto& entry:mGame.mPlayers) {
            auto& p=entry.second;
            if (p.mUnknown30==bet.source) services.challenge(1,p.mUnknown40,p.mId);
        }
        return;
    }
    std::string name;
    for (const auto& entry:mGame.mPlayers) {
        auto& p=entry.second;
        if (p.mUnknown30==bet.target) name=p.mUnknown40;
    }
    auto format=Label("pc_matchmaking_messages","challenge_waiting");
    // Empty names use the null ByteString representation on PC. Its
    // formatter emits the literal placeholder for that missing argument.
    auto text=gpg::STR_Printf(format.c_str(),name.empty()?"(null)":name.c_str());
    const float elapsed=responseTime-mBetTime;
    const int ticks=elapsed>=-2147483648.f && elapsed<2147483648.f?int(elapsed):0;
    text.append(static_cast<unsigned char>(ticks)/3,'.');
    if (mHost.dialog) {
        DialogRequest request;
        request.text=text.c_str();
        request.pause=true;
        mHost.dialog(request);
    }
}

void SCGameSessionManager::UpdateBet(const GSMBet& bet,unsigned local,float seconds) {
    mBetTime-=seconds;
    if (mBetTime<0 || bet.state==7) {
        if (mHost.toggleDialog) mHost.toggleDialog(false);
        auto& services=*mHost.services;
        auto text=Label("pc_matchmaking_messages","rejected_notification");
        if (services.notice) services.notice(text);
    } else if (bet.state==4 || bet.state==5) {
        Waiting(bet,local);
    } else if (bet.state==6) {
        if (mHost.toggleDialog) mHost.toggleDialog(false);
        auto& services=*mHost.services;
        auto format=Label("pc_matchmaking_messages","stakes_raised_notification");
        auto text=gpg::STR_Printf(format.c_str(),mGame.mUnknownC0);
        if (services.notice) services.notice(text);
    }
}

void SCGameSessionManager::SessionUpdate(float seconds) {
    std::lock_guard lock(mMutex);
    auto* frames=mHost.services?mHost.services->frames:nullptr;
    if (frames && frames->request.state)
        UpdateBet(frames->request,frames->start?frames->start->localIndex:255,seconds);
    if (mLaunching) {
        mCountdown-=seconds;
        ShowLaunching();
    }

    auto link=mTransport?mTransport->connection:nullptr;
    std::string reason;
    if (mState==1 && Active() && mGame.mUnknownD1 && mGame.mUnknown19C &&
        PlayerCount()==mGame.mUnknown24 && link && link->CheckConnections(reason) &&
        mGame.mUnknown1A0==3 && !mGame.mUnknown1B4) {
        Launch();
        return;
    }
    // The executable compares zero strictly above the remaining time.
    if (mCountdown<0 && mGame.mUnknown1B4 && link && link->CheckFinalized(reason)) {
        mGame.mUnknown1B4=false;
        mLaunching=false;
        if (Active()) Launch(false);
    }
}
} // namespace Moho

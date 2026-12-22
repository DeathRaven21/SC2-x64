#include "GSMLobby.h"
#include "GSMConnectionAdapter.h"
#include "GameSessionManager.h"
#include <utility>

namespace Moho {
bool GSMConnection::ReadGame(GSMGameData& game) const {                    // 0xaeea40
    std::unique_lock lock(mMutex);
    auto* manager=mCurrent;
    if (!manager) return false;
    // Preserve a shared owner, when present, across the original unlock.
    auto owner=manager->weak_from_this().lock();
    lock.unlock();
    return manager->ReadGame(game);
}

GSMLobby::GSMLobby(Factories factories)
    : mLink(std::make_shared<GSMConnection>()),mFactories(std::move(factories)) {
    mLink->Adapter();
    StartSteam();
}

GSMLobby::~GSMLobby() {
    std::lock_guard lock(mMutex);
    if (auto provider=mSteam) provider->Shutdown();
}

GSMLobby::SteamProvider* GSMLobby::StartSteam() {
    std::lock_guard lock(mMutex);
    if (!mSteam && (mFactories.steamForLink || mFactories.steam)) {
        mSteam=mFactories.steamForLink?mFactories.steamForLink(mLink):mFactories.steam();
        if (mSteam) {
            std::weak_ptr<SteamProvider> weak=mSteam;
            auto& hooks=mLink->Adapter().hooks;
            hooks.providerReady=[weak] {
                auto p=weak.lock();
                return p && p->Ready();
            };
            hooks.validate=[weak](const GSMPlayerData& player) {
                auto p=weak.lock();
                return p && p->Validate(player);
            };
            hooks.joinedProvider=[weak](GameSessionManager* manager) {
                if (auto p=weak.lock()) p->Joined(manager);
            };
            hooks.leaveProvider=[weak] { if (auto p=weak.lock()) p->Leave(); };
        }
    }
    return mSteam.get();
}

GSMLobby::SteamProvider* GSMLobby::Steam() const {
    std::lock_guard lock(mMutex);
    return mSteam.get();
}

bool GSMLobby::ReleaseSteam() {
    std::lock_guard lock(mMutex);
    mSteam.reset();
    return false;
}

GSMLobby::LANProvider* GSMLobby::StartLAN() {
    std::lock_guard lock(mMutex);
    if (!mLAN && mFactories.lan) mLAN=mFactories.lan();
    return mLAN.get();
}

GSMLobby::LANProvider* GSMLobby::LAN() const {
    std::lock_guard lock(mMutex);
    return mLAN.get();
}

bool GSMLobby::ReleaseLAN() {
    std::lock_guard lock(mMutex);
    mLAN.reset();
    return false;
}

std::string GSMLobby::PlayerName() const {
    std::lock_guard lock(mMutex);
    if (auto p=mSteam; p && p->HasProfile()) return p->PlayerName();
    return "Default";
}

void GSMLobby::Bind(GSMConnection::Lobby& lobby) const {
    std::lock_guard lock(mMutex);
    if (mSteam) {
        std::weak_ptr<SteamProvider> weak=mSteam;
        lobby.beginSteam=[weak](const GSMGameData& game) {
            if (auto p=weak.lock()) p->Begin(game);
        };
        lobby.launchProvider=[weak] { if (auto p=weak.lock()) p->Launch(); };
        lobby.removeProvider=[weak](const GSMPlayerData& player) {
            if (auto p=weak.lock()) p->Remove(player);
        };
        lobby.publishProvider=[weak](const GSMGameData& game) {
            if (auto p=weak.lock()) p->Publish(game);
        };
        lobby.closeSteam=[weak] { if (auto p=weak.lock()) p->Close(); };
    } else {
        lobby.beginSteam={};
        lobby.launchProvider={};
        lobby.removeProvider={};
        lobby.publishProvider={};
        lobby.closeSteam={};
    }
    if (mLAN) {
        std::weak_ptr<LANProvider> weak=mLAN;
        lobby.beginLAN=[weak](const GSMGameData& game,unsigned flags) {
            if (auto p=weak.lock()) p->Begin(game,flags);
        };
        lobby.closeLAN=[weak] { if (auto p=weak.lock()) p->Close(); };
    } else {
        lobby.beginLAN={};
        lobby.closeLAN={};
    }
}
} // namespace Moho

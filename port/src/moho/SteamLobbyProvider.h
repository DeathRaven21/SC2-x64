#pragma once
#include "GSMLobby.h"
#include "SteamConnObject.h"

namespace Moho {
// Host callbacks provide the platform interface. The lobby only owns the
// provider, so releasing the lobby invalidates its poll callbacks too.
class SteamLobbyProvider final : public GSMLobby::SteamProvider {
public:
    using Services=SteamConnObject::Services;
    explicit SteamLobbyProvider(Services,std::weak_ptr<GSMConnection>);
    static GSMLobby::Factories::SteamForLink Factory(Services);
    void Bind(GSMUpdateServices&) const;
    std::weak_ptr<SteamConnObject> Owner() const { return mOwner; }

    bool Ready() const override;
    bool HasProfile() const override { return mOwner->Connected(); }
    std::string PlayerName() const override { return mOwner->PlayerName(); }
    void Begin(const GSMGameData& game) override { mOwner->Begin(game); }
    void Launch() override { mOwner->LaunchGame(); }
    void Remove(const GSMPlayerData& player) override { mOwner->Remove(player); }
    void Publish(const GSMGameData& game) override { mOwner->Publish(game); }
    bool Validate(const GSMPlayerData& player) override { return mOwner->Validate(player); }
    void Joined(GameSessionManager* manager) override { mOwner->Joined(manager); }
    void Leave() override { mOwner->LeaveLobby(); }
    void Close() override { mOwner->Close(); }
    void Shutdown() override { mOwner->Close(); }

private:
    std::shared_ptr<SteamConnObject> mOwner;
};
} // namespace Moho

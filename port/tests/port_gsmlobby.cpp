#include "GSMLobby.h"
#include "GSMUpdate.h"
#include "GameSessionManager.h"
#include "SteamLobbyProvider.h"
#include "GSMConnectionAdapter.h"
#include "GSMGameData.h"
#include "gsmlobby_fixture.h"

namespace gsmlobby {
using namespace Moho;
struct Platform final : GSMLobby::SteamProvider {
    unsigned calls=0;
    Platform() { std::printf(" S"); }
    ~Platform() override { std::printf(" s"); }
    bool Ready() const override { return true; }
    bool HasProfile() const override { return profile; }
    std::string PlayerName() const override { std::printf(" N"); return name; }
    void Begin(const GSMGameData&) override { calls|=1; }
    void Launch() override { calls|=2; }
    void Remove(const GSMPlayerData&) override { calls|=4; }
    void Publish(const GSMGameData&) override { calls|=8; }
    bool Validate(const GSMPlayerData&) override { calls|=16; return true; }
    void Joined(GameSessionManager*) override { calls|=32; }
    void Leave() override { calls|=64; }
    void Close() override { calls|=128; }
    void Shutdown() override { std::printf(" X"); }
};
struct Local final : GSMLobby::LANProvider {
    unsigned calls=0;
    Local() { std::printf(" L"); }
    ~Local() override { std::printf(" l"); }
    void Begin(const GSMGameData&,unsigned flags) override { Check(flags==29); calls|=1; }
    void Close() override { calls|=2; }
};

struct Native {
    // Hold the transport beyond the owner's lifetime, as a session may do.
    std::shared_ptr<GSMConnection> link;
    std::unique_ptr<GSMLobby> owner;
    Native(): owner(std::make_unique<GSMLobby>(GSMLobby::Factories{
            [] { return std::make_unique<Platform>(); },[] { return std::make_unique<Local>(); }})) {
        link=owner->Link();
        Check(!link->Phase() && !link->Mode() && !link->HasSession());
        Check(owner->Steam() && !owner->LAN());
        Check(link->PeerSnapshot().empty() && link->Adapter().Pending().empty());
        Check(link->Adapter().Established().empty() && link->Adapter().Connections(0).empty());
        auto& invite=owner->PendingInvite();
        Check(!invite.id228 && !invite.id230 && invite.player.mUnknown10==~0u);
    }
    void Show() {
        auto steam=owner->Steam();
        auto lan=owner->LAN();
        auto& hooks=link->Adapter().hooks;
        State(steam,lan,owner->PlayerName(),hooks.providerReady());
        GSMConnection::Lobby callbacks;
        callbacks.hostId=109;
        owner->Bind(callbacks);
        Check(callbacks.hostId==109);
        Check(bool(callbacks.beginSteam)==bool(steam) && bool(callbacks.beginLAN)==bool(lan));
        GSMGameData game;
        GSMPlayerData player;
        if (steam) {
            callbacks.beginSteam(game);
            callbacks.launchProvider();
            callbacks.removeProvider(player);
            callbacks.publishProvider(game);
            Check(hooks.validate(player));
            hooks.joinedProvider(nullptr);
            hooks.leaveProvider();
            callbacks.closeSteam();
            Check(static_cast<Platform*>(steam)->calls==255);
        }
        if (lan) {
            callbacks.beginLAN(game,29);
            callbacks.closeLAN();
            Check(static_cast<Local*>(lan)->calls==3);
        }
    }
    void StartSteam() {
        auto* first=owner->StartSteam();
        Check(first && owner->StartSteam()==first);
    }
    void StartLAN() {
        auto* first=owner->StartLAN();
        Check(first && owner->StartLAN()==first);
    }
    void ReleaseSteam() { Check(!owner->ReleaseSteam()); }
    void ReleaseLAN() { Check(!owner->ReleaseLAN()); }
    void Invite(U i) {
        GSMLobby::Invitation invite;
        invite.value238=i;
        Check(!invite.id228 && !invite.id230 && invite.player.mUnknown10==~0u);
        gsmplayer::Fields(i,[&](U,auto value,auto member) {
            member(invite.player)=value;
            Check(member(invite.player)==value);
        });
    }
    ~Native() {
        GSMConnection::Lobby callbacks;
        owner->Bind(callbacks);
        owner.reset();
        Check(!link->Adapter().hooks.providerReady());
        if (callbacks.closeSteam) callbacks.closeSteam();
        if (callbacks.closeLAN) callbacks.closeLAN();
    }
};

void ProviderIntegration() {
    GSMLobby empty({});
    Check(!empty.Steam() && !empty.StartSteam());
    unsigned calls=0,shutdowns=0;
    SteamLobbyProvider::Services services;
    services.initialize=[] { return true; };
    services.subscribed=[] { return true; };
    services.friends.localUser=[] { return SteamConnObject::Id{4321}; };
    services.friends.persona=[](SteamConnObject::Id user) {
        Check(user==4321);
        return std::string("Synthetic Host");
    };
    services.shutdown=[&] { ++shutdowns; };
    services.requestLeaderboards=[&] { ++calls; };
    GSMLobby::Factories factories;
    factories.steam=[] { Check(false);return std::unique_ptr<Platform>{}; };
    factories.steamForLink=SteamLobbyProvider::Factory(std::move(services));
    GSMConnection::Lobby callbacks;
    GSMUpdateServices update;
    std::weak_ptr<SteamConnObject> provider;
    std::shared_ptr<GSMConnection> link;
    {
        GSMLobby lobby(std::move(factories));
        link=lobby.Link();
        auto* adapter=dynamic_cast<SteamLobbyProvider*>(lobby.Steam());
        Check(adapter && adapter->HasProfile() && !adapter->Ready());
        Check(lobby.PlayerName()=="Synthetic Host");
        lobby.Bind(callbacks);
        adapter->Bind(update);
        provider=adapter->Owner();
        auto& hooks=link->Adapter().hooks;
        Check(update.platformAvailable && update.playerName()==lobby.PlayerName());
        Check(update.userId()==4321 && !hooks.providerReady());
        GSMGameData game;
        game.mUnknownD1=false;
        GSMPlayerData player;
        callbacks.beginSteam(game);
        Check(calls==1 && hooks.providerReady() && hooks.validate(player));
        callbacks.publishProvider(game);
        callbacks.removeProvider(player);
        callbacks.launchProvider();
        Check(!hooks.providerReady() && provider.lock()->InGame());
        callbacks.closeSteam();
        Check(!provider.lock()->InGame());
        Check(update.acceptInvite(true,0,7,12));
        auto manager=GameSessionManager::Create(game,0);
        hooks.joinedProvider(manager.get());
        Check(provider.lock()->Snapshot().state==5 && !hooks.providerReady() && calls==2);
        hooks.leaveProvider();
        Check(!hooks.providerReady());
        Check(!lobby.ReleaseSteam() && provider.expired() && shutdowns==1);
        Check(!hooks.validate(player) && !update.acceptInvite(false,0,7,12));
        Check(update.userId()==0 && update.playerName()=="Default");
        Check(lobby.StartSteam() && !hooks.providerReady());
        callbacks.beginSteam(game);
        Check(!hooks.providerReady() && calls==2);
        lobby.Bind(callbacks);
        callbacks.beginSteam(game);
        Check(hooks.providerReady() && calls==3);
    }
    Check(shutdowns==2 && !link->Adapter().hooks.providerReady());
    callbacks.closeSteam();
    Check(shutdowns==2);
}
} // namespace gsmlobby
int main(int argc,char** argv) {
    gsmlobby::ProviderIntegration();
    return gsmlobby::Run<gsmlobby::Native>(argc,argv);
}

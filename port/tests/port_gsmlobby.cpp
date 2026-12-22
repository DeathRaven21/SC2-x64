#include "GSMLobby.h"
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
} // namespace gsmlobby
int main(int argc,char** argv) { return gsmlobby::Run<gsmlobby::Native>(argc,argv); }

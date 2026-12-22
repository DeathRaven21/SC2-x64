#include "GameSessionManager.h"
#include "SteamConnObject.h"
#include "InviteAccepter.h"
#include "SessionExit.h"
#include "GSMPlayerData.h"
#include "asyncnetwork_native.h"
#include "inviteaccepter_fixture.h"
#include "gpg/Log.h"

namespace inviteaccepter {
struct Native : gpg::LogTarget {
    Trial& t;
    asyncnetwork::Queue q;
    Moho::SessionPhase phase;
    Moho::SessionExit exit{phase};
    U gate=0;
    Moho::InviteAccepter accepter;
    std::unique_ptr<Moho::SteamConnObject> owner;
    Moho::InviteAccepter& Worker() { return owner?owner->Invites():accepter; }
    explicit Native(Trial& trial):t(trial),accepter(Services()) {
        if (t.provider) {
            Moho::SteamConnObject::Services services;
            services.invites=Services();
            services.friends.localUser=[this] { return t.User(); };
            services.readGame=[this](GSMGameData& game) {
                game.mUnknown1A5=t.ranked();
                return t.Read();
            };
            owner=std::make_unique<Moho::SteamConnObject>(std::move(services));
            if (t.inGame()) {
                auto manager=GameSessionManager::Create(GSMGameData{},0);
                Check(owner->JoinLobby(false,0,0,0) && owner->Joined(manager.get()));
                Check(owner->LaunchGame() && owner->InGame());
            }
        }
        gpg::GetLogBuffer()->AddTarget(this);
    }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::printf(" [%s]",text.c_str());
    }
    Moho::InviteAccepter::Services Services() {
        Moho::InviteAccepter::Services services;
        services.worker=q.Services();
        services.worker.sleep=[this](U ms) {
            q.Sleep(ms);
            if (!Worker().Active()) return;
            gate=t.Step();
            if (gate && exit.Pending()) exit.Apply();
            Worker().SetReady(gate!=4);
        };
        services.exit=&exit;
        services.canAccept=[this] { return gate!=1 && gate!=2 && gate!=3; };
        services.local=[this] {
            Moho::FrontendPlayer local;
            local.platform=t.Platform();
            if (t.UserPresent()) local.userID=[this] { return t.User(); };
            local.displayName=[this](Id id) { return t.Name(id); };
            return local;
        };
        services.queue=[this](Id lobby,Id sender,U direct,const GSMPlayerData& player,bool active) {
            t.Record(lobby,sender,direct,Id(player.mId),player.mUnknown10,player.mUnknown40,active);
        };
        return services;
    }
    bool Accept(Id sender,Id lobby,bool direct) {
        return direct?accepter.Accept(lobby):accepter.Accept(sender,lobby);
    }
    void Receive(Id sender,Id lobby,bool launch,bool post) {
        auto& events=owner->Events();
        if (post) {
            if (launch) events.LaunchedFromInvite(lobby);
            else events.OnInviteAccepted(lobby,sender);
            owner->Queue().Dispatch();
        } else if (launch) events.Callbacks().launchedFromInvite(lobby);
        else events.Callbacks().inviteAccepted(sender,lobby);
    }
    bool Running() { return Worker().Current()==Moho::InviteAccepter::Status::Running; }
    void Pump() {
        q.Pump();
        Check(Worker().Current()==Moho::InviteAccepter::Status::Complete);
    }
};
} // namespace inviteaccepter
int main(int argc,char** argv) { return inviteaccepter::Run<inviteaccepter::Native>(argc,argv); }

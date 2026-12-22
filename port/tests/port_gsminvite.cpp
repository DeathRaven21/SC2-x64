#include "GSMUpdate.h"
#include "GSMConnectionAdapter.h"
#include "GameSessionManager.h"
#include "NetConnector.h"
#include "SessionExit.h"
#include "gsminvite_fixture.h"

namespace gsminvite {
using namespace Moho;
struct Probe final : CNetNullConnector {
    std::weak_ptr<INetConnector> self;
    std::weak_ptr<INetConnector> Self() const override { return self; }
};
struct Factory final : NetConnectorFactory {
    std::shared_ptr<Probe> probe=std::make_shared<Probe>();
    explicit Factory(bool live) { if (live) probe->self=probe; }
    INetConnector* CreateTCP(uint16_t) override { std::abort(); }
    INetConnector* CreateUDP(uint16_t,const std::weak_ptr<INetNATTraversalProvider>&) override {
        std::abort();
    }
    INetConnector* CreateSteam() override { std::printf(" create");return probe.get(); }
};
struct Native {
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    std::shared_ptr<GameSessionManager> manager;
    SessionPhase phase{};
    SessionExit exit{phase};
    GSMUpdateServices services;
    explicit Native(Trial t) {
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->factory=std::make_shared<Factory>(t.Live());
        link->SetLobby(lobby);
        exit.Bind(link);
        exit.Subscribe(Exit);
        if (t.Notify()) {
            services.invitationStarted=Started;
            exit.SubscribeGame([](const GSMGameData& g){ Game(g.mUnknownBC); });
        }
        services.playerName=[t]{return t.Name();};
        services.userId=[t]{return t.User();};
        services.flag2E0=t.Flag();
        services.flag3C=t.Voice();
        services.acceptInvite=[t](bool flag,Byte mode,Id session,Id inviter) {
            Offer(flag,mode,session,inviter);
            return t.Accept();
        };
        GSMGameData g;
        g.mUnknownD1=t.Ranked();
        g.mUnknownDD=t.Campaign();
        g.mUnknownBC=t.Seed();
        manager=GameSessionManager::Create(g,0);
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        manager->SetTransport(transport);
        if (t.Manager()) Check(link->Attach(manager.get()));
        if (t.Phase()==1) Check(link->Start(g,0));
        if (t.Phase()==2) link->Adapter().BeginJoin(GSMPlayerData{},false);
        if (t.Phase()==4) Check(link->AnnounceLaunch());
    }
    void Queue(Trial t,U j) {
        GSMPlayerData p;
        p.mUnknown10=45+j;
        p.mUnknown40=t.Name();
        link->QueueInvite(t.Inviter(j),t.Session(j),t.Type(j),p,t.Platform());
        auto copy=link->InvitationPlayer();
        Check(copy.mUnknown10==45+j && copy.mUnknown40==p.mUnknown40);
    }
    void Request() { link->RequestDisconnect(exit); }
    void Loss(bool direct) {
        if (direct) link->HandleProviderLoss(exit);
        else link->QueueProviderLoss();
    }
    void Step() { link->ProcessEvents(exit,services); }
    void Show() {
        State(link->Phase(),link->Mode(),exit.Pending(),!link->Connector().expired(),
              link->InviteQueued(),exit.Done(),link->HasSession(),manager->SessionState());
        auto p=link->JoiningPlayer();
        Player(Id(p.mId),p.mUnknown10,p.mUnknown2A,p.mUnknown2B,p.mUnknown08,p.mUnknown3C,p.mUnknown40.c_str());
    }
};
} // namespace gsminvite
int main(int argc,char** argv) { return gsminvite::Run<gsminvite::Native>(argc,argv); }

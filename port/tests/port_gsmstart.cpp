#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "NetConnector.h"
#include "gsmstart_fixture.h"

namespace gsmstart {
using namespace Moho;
struct Probe final : CNetNullConnector {
    std::weak_ptr<INetConnector> self;
    std::weak_ptr<INetConnector> Self() const override { return self; }
};
struct Factory final : NetConnectorFactory {
    std::shared_ptr<Probe> probe;
    explicit Factory(Trial t) {
        if (t.Connector()) probe=std::make_shared<Probe>();
        if (t.Connector()==2) probe->self=probe;
        if (t.Connector()==3) {
            auto expired=std::make_shared<Probe>();
            probe->self=expired;
        }
    }
    INetConnector* CreateTCP(uint16_t) override { std::abort(); }
    INetConnector* CreateUDP(uint16_t port,const std::weak_ptr<INetNATTraversalProvider>& nat) override {
        Check(nat.expired());
        Create(2,port);
        return probe.get();
    }
    INetConnector* CreateSteam() override {
        Create(4,0);
        return probe.get();
    }
};
struct Native {
    Trial t;
    GSMGameData game;
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    std::shared_ptr<GameSessionManager> other=GameSessionManager::Create(),s;
    explicit Native(Trial input):t(input) {
        game.mUnknown44=t.Port();
        game.mUnknownD1=t.UseConnector();
        s=GameSessionManager::Create(game,45);
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=t.Mode();
        lobby->factory=std::make_shared<Factory>(t);
        lobby->udpProvider=t.ProviderBits()&1;
        if (t.ProviderBits()&2) {
            lobby->beginSteam=[](const GSMGameData& g) { BeginSteam(g.mUnknown44); };
            lobby->launchProvider=[this] { Launch(s->SessionState(),link->Phase()); };
        }
        if (t.ProviderBits()&4) lobby->beginLAN=[](const GSMGameData& g,U flags) {
            BeginLAN(g.mUnknown44,flags);
        };
        link->SetLobby(lobby);
        if (t.Busy()) Check(link->Attach(other.get()));
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        s->SetTransport(transport);
    }
    ~Native() { if (t.Busy()) Check(link->Detach(other.get())); }
    void Start() {
        auto ok=t.ThroughManager()?s->StartHostedGame(t.Flags()):link->Start(game,t.Flags());
        Display(ok,s->SessionState(),link->Phase(),link->IsCurrent(s.get()),!link->Connector().expired());
    }
};
} // namespace gsmstart
int main(int argc,char** argv) { return gsmstart::Run<gsmstart::Native>(argc,argv); }

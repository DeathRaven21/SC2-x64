#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GameSessionManager.h"
#include "NetConnector.h"
#include "SessionExit.h"
#include "gsmclose_fixture.h"

namespace gsmclose {
using namespace Moho;
struct Peer final : INetConnection {
    U id=0;
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage&) override { Check(false); }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override { Check(false); }
    std::uint64_t SteamId() const override { return 0; }
};
struct Probe final : CNetNullConnector {
    std::weak_ptr<INetConnector> self;
    std::shared_ptr<Probe>* owner=nullptr;
    U waits=0;
    bool trace=true;
    void Release() override { if (trace) std::printf(" release"); }
    void Poll() override {
        if (trace) std::printf(" poll");
        if (!waits) owner->reset();
    }
    std::weak_ptr<INetConnector> Self() const override { return self; }
};
struct Factory final : NetConnectorFactory {
    std::shared_ptr<Probe> owner=std::make_shared<Probe>();
    explicit Factory(Trial t) {
        owner->self=owner;
        owner->owner=&owner;
        owner->waits=t.Waits();
    }
    INetConnector* CreateUDP(uint16_t,const std::weak_ptr<INetNATTraversalProvider>&) override {
        return owner.get();
    }
    INetConnector* CreateTCP(uint16_t) override { std::abort(); }
    INetConnector* CreateSteam() override { std::abort(); }
    void Wait(U ms) {
        Check(owner && ms==25 && owner->waits);
        std::printf(" wait%u",ms);
        if (!--owner->waits) owner.reset();
    }
};
struct Native {
    Peer peer;
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    std::shared_ptr<GameSessionManager> manager=GameSessionManager::Create();
    SessionPhase phase{};
    SessionExit exit{phase};
    explicit Native(Trial t) {
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        manager->SetTransport(transport);
        auto factory=std::make_shared<Factory>(t);
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=2;
        lobby->udpProvider=true;
        lobby->factory=factory;
        if (t.Steam()) lobby->closeSteam=[this]{ Provider(1); };
        if (t.Lan()) lobby->closeLAN=[this]{ Provider(2); };
        lobby->waitMilliseconds=[factory](U ms){ factory->Wait(ms); };
        link->SetLobby(lobby);
        GSMGameData game;
        game.mUnknownD1=t.Connector()!=0;
        Check(link->Start(game,0));
        if (t.Connector()==1) factory->owner.reset();
        if (t.Attached()) Check(link->Attach(manager.get()));
        if (t.Pending()) link->Adapter().AddPending(peer,213,25);
        if (t.Mapped()) link->SetPeer(7,&peer);
        phase.phase=t.Phase();
        exit.Bind(link);
        exit.Subscribe(Notice);
    }
    void Provider(U type) {
        Closed(type,link->Adapter().CloseQueued(),link->Phase(),link->HasSession());
    }
    void Close(bool immediate) { link->Close(immediate); }
    void Drain() { link->ProcessQueuedClose(); }
    void Detach() { std::printf(" detach%u",link->Detach(manager.get())); }
    void Reset() { link->Reset(); }
    void Exit(U reason,bool now) { exit.Request(int(reason),now); }
    void Apply() { exit.Apply(); }
    void Show() {
        auto& a=link->Adapter();
        State(link->Phase(),a.CloseQueued(),link->HasSession(),U(link->PeerSnapshot().size()),
              U(a.Pending().size()),a.PendingSince(peer).has_value(),a.PendingId(peer).has_value(),
              !link->Connector().expired(),manager->SessionState(),phase.phase,phase.pendingExit,exit.Done());
    }
};
// Exercise the native ownership guard when the host changes during a wait.
static void Replacement() {
    GSMConnection link;
    GSMGameData game;
    game.mUnknownD1=true;
    auto first=std::make_shared<Factory>(Trial{18});
    auto second=std::make_shared<Factory>(Trial{0});
    first->owner->trace=false;
    auto a=std::make_shared<GSMConnection::Lobby>();
    a->mode=2;
    a->udpProvider=true;
    a->factory=first;
    auto b=std::make_shared<GSMConnection::Lobby>(*a);
    b->factory=second;
    a->waitMilliseconds=[&](U ms) {
        Check(ms==25 && first->owner);
        link.SetLobby(b);
        Check(link.Start(game,0));
        first->owner.reset();
    };
    link.SetLobby(a);
    Check(link.Start(game,0));
    link.Close(true);
    Check(link.Connector().lock()==second->owner);
}
} // namespace gsmclose
int main(int argc,char** argv) {
    gsmclose::Replacement();
    return gsmclose::Run<gsmclose::Native>(argc,argv);
}

#include "GSMUpdate.h"
#include "GSMConnectionAdapter.h"
#include "GameSessionManager.h"
#include "GSMGameMessage.h"
#include "GSMMessageFields.h"
#include "NetConnector.h"
#include "SessionExit.h"
#include "gsmpoll_fixture.h"

std::uint32_t PLAT_GetTickCount() { return std::uint32_t(std::uint64_t(gsmpoll::now)*1000u/1024u); }
void PLAT_QueryPerformanceCounter(std::int64_t* value) { *value=gsmpoll::now; }
void PLAT_QueryPerformanceFrequency(std::int64_t* value) { *value=1024; }

namespace gsmpoll {
using namespace Moho;
struct Endpoint final : INetConnection {
    U id=0;
    float age=0;
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return age; }
    void Send(const CMessage& m) override { gsmpoll::Send(id,m.Data(),U(m.Size())); }
    void CloseSend() override {}
    std::string AddressString() const override { return "offline"; }
    void Disconnect() override { gsmpoll::Disconnect(id); }
    std::uint64_t SteamId() const override { return 0; }
};
struct Probe final : CNetNullConnector {
    Endpoint* incoming=nullptr;
    std::weak_ptr<INetConnector> self;
    U count=0,next=0;
    std::weak_ptr<INetConnector> Self() const override { return self; }
    bool Pending(std::uint64_t& id) override {
        id=0x9012345600000000ULL+next;
        return next<count;
    }
    bool Pending(U& ip,unsigned short& port) override {
        ip=0x12340000+next;
        port=static_cast<unsigned short>(5010+next);
        return next<count;
    }
    INetConnection* Accept(std::uint64_t id) override {
        auto& p=incoming[next++];
        gsmpoll::Accept(p.id,id,0);
        return &p;
    }
    INetConnection* Accept(U ip,unsigned short port) override {
        auto& p=incoming[next++];
        gsmpoll::Accept(p.id,ip,port);
        return &p;
    }
    void Poll() override { gsmpoll::Poll(); }
};
struct Factory final : NetConnectorFactory {
    std::shared_ptr<Probe> probe=std::make_shared<Probe>();
    Factory() { probe->self=probe; }
    INetConnector* CreateUDP(uint16_t,const std::weak_ptr<INetNATTraversalProvider>&) override {
        return probe.get();
    }
    INetConnector* CreateTCP(uint16_t) override { std::abort(); }
    INetConnector* CreateSteam() override { return probe.get(); }
};
void CheckDispatch() {
    struct Manager final : GameSessionManager {
        U count=0;
        void SessionUpdate(float seconds) override {
            Check(seconds==.25f);
            ++count;
        }
    };
    auto owner=std::make_shared<GSMConnection>();
    auto manager=std::make_shared<Manager>();
    SessionPhase phase{};
    SessionExit exit{phase};
    GSMUpdateServices services;
    Check(owner->Attach(manager.get()));
    owner->Poll(.25f,exit,services);
    Check(manager->count==1);
    bool called=false;
    services.updateManager=[&](GameSessionManager& session,float seconds) {
        Check(&session==manager.get() && seconds==.75f);
        called=true;
    };
    owner->Poll(.75f,exit,services);
    Check(manager->count==1 && called);
    Check(owner->Detach(manager.get()));
    services.updateManager={};
    owner->Poll(1.f,exit,services);
    Check(manager->count==1);
}

struct Native {
    Endpoint peers[8];
    std::shared_ptr<GameSessionManager> manager;
    std::shared_ptr<GSMConnection> owner=std::make_shared<GSMConnection>();
    GSMConnection& link=*owner;
    GSMConnectionAdapter& adapter=link.Adapter();
    GSMUpdateServices services;
    SessionPhase phase{};
    SessionExit exit{phase};
    explicit Native(Trial t) {
        for (U j=0;j<8;++j) {
            peers[j].id=11+j;
            peers[j].age=t.Age(j);
        }
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        auto factory=std::make_shared<Factory>();
        factory->probe->incoming=peers+6;
        factory->probe->count=t.Arrival();
        lobby->factory=factory;
        lobby->hostId=11;
        lobby->mode=t.Mode();
        lobby->udpProvider=true;
        lobby->beginSteam=[](auto&){};
        lobby->removeProvider=[](auto& p){ Removed(p.mUnknown10); };
        lobby->removeVoice=Mute;
        link.SetLobby(lobby);
        adapter.hooks.providerReady=[t]{return t.Ready();};
        adapter.hooks.joinResult=[](bool ok,U reason,auto*){ Report(ok,reason); };
        GSMGameData game;
        for (U j=0;j<4;++j) {
            auto& p=game.mPlayers.emplace(Byte(j),GSMPlayerData{})->second;
            p.mUnknown10=j==3?22:11+j;
            p.mUnknown28=Byte(j);
        }
        manager=GameSessionManager::Create(game,22);
        manager->AddListener(1,[](auto& e){ Joined(e.success,e.value);return true; });
        manager->AddListener(5,[](auto&){ Lost();return true; });
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=owner;
        manager->SetTransport(transport);
        Check(link.Attach(manager.get()));
        GSMGameData start;
        start.mUnknownD1=t.Active();
        Check(link.Start(start,0));
        if (t.Phase()==4) Check(link.AnnounceLaunch());
        if (t.Phase()==2 || t.Phase()==3) adapter.BeginJoin(GSMPlayerData{},t.Report());
        if (t.Phase()==3) {
            adapter.AddPending(peers[0],now);
            CMessage message(0x84);
            CMessageStream stream(message);
            Check(gsm_message::Writer{stream}(22u) && WriteGSMGameData(stream,game,t.Mode()));
            Check(adapter.Receive(message,&peers[0]));
        }
        for (U j=0;j<t.Count();++j) link.SetPeer(11+j,&peers[j]);
        for (U j=0;j<t.Pending();++j)
            adapter.AddPending(peers[3+j],t.Since(j),t.HasId(j)?std::optional<U>(63+j):std::nullopt);
        adapter.BeginNetworkTest(t.Duration(),t.Rate());
        services.platformAvailable=t.Callbacks();
        services.updateProvider=Provider;
        services.runCallbacks=RunCallbacks;
        services.refreshProvider=Refresh;
        services.established=Established;
        services.pendingPlayer=Notice;
        if (t.Report()) services.updateVoice=VoiceTick;
        if (t.Active()) services.updateManager=[this](GameSessionManager& s,float dt) {
            Check(manager.get()==&s);
            ManagerTick(dt);
        };
        link.QueuePlayer(t.Notice());
        Check(link.Phase()==t.Phase());
    }
    void Step(Trial t) {
        link.Poll(t.Seconds(),exit,services);
        State(link.Phase(),U(adapter.Pending().size()),U(link.PeerSnapshot().size()),
              U(manager->CopyGame()->mPlayers.size()),adapter.CloseQueued(),adapter.TestSettings().duration);
        for (U i=3;i<8;++i)
            std::printf(" %u%u",adapter.PendingSince(peers[i]).has_value(),adapter.PendingId(peers[i]).has_value());
        Check(adapter.Established().empty());
    }
};
} // namespace gsmpoll

int main(int argc,char** argv) {
    gsmpoll::CheckDispatch();
    return gsmpoll::Run<gsmpoll::Native>(argc,argv);
}

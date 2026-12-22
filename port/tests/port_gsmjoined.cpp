#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GSMGameMessage.h"
#include "GSMMessageFields.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "NetConnector.h"
#include "gsmjoined_fixture.h"

std::uint32_t PLAT_GetTickCount() { return std::uint32_t(std::uint64_t(gsmjoined::timestamp)/1000u); }
void PLAT_QueryPerformanceCounter(std::int64_t* counter) { *counter=gsmjoined::timestamp; }
void PLAT_QueryPerformanceFrequency(std::int64_t* frequency) { *frequency=1000000; }

namespace gsmjoined {
using namespace Moho;
struct Peer final : INetConnection {
    U id=0;
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& message) override { Sent(id,message.Data(),message.Size()); }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override { Check(false); }
    std::uint64_t SteamId() const override { return 0; }
};

struct Probe final : CNetNullConnector {
    std::weak_ptr<INetConnector> self;
    Peer peer;
    Probe() { peer.id=1; }
    std::weak_ptr<INetConnector> Self() const override { return self; }
    INetConnection* Accept(std::uint64_t id) override { Endpoint(false,id,0);return &peer; }
    INetConnection* Connect(std::uint64_t id) override { Endpoint(true,id,0);return &peer; }
    INetConnection* Accept(std::uint32_t a,std::uint16_t p) override { Endpoint(false,a,p);return &peer; }
    INetConnection* Connect(std::uint32_t a,std::uint16_t p) override { Endpoint(true,a,p);return &peer; }
};
struct Factory final : NetConnectorFactory {
    std::shared_ptr<Probe> probe=std::make_shared<Probe>();
    Factory() { probe->self=probe; }
    INetConnector* CreateTCP(uint16_t) override { std::abort(); }
    INetConnector* CreateUDP(uint16_t,const std::weak_ptr<INetNATTraversalProvider>&) override {
        return probe.get();
    }
    INetConnector* CreateSteam() override { return probe.get(); }
};
struct Native {
    std::shared_ptr<Factory> factory=std::make_shared<Factory>();
    Peer host;
    Peer& peer=factory->probe->peer;
    std::shared_ptr<GameSessionManager> manager=GameSessionManager::Create();
    GSMConnection link;
    GSMConnectionAdapter& adapter=link.Adapter();
    explicit Native(Trial t) {
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=t.Mode();
        lobby->hostId=t.Host();
        lobby->factory=factory;
        lobby->udpProvider=true;
        lobby->beginLAN=[](auto&,U){};
        lobby->beginSteam=[](auto&){};
        lobby->launchProvider=[] { std::printf(" launch"); };
        lobby->removeProvider=[](auto&){ std::printf(" remove"); };
        lobby->removeVoice=[](U id){ std::printf(" mute%u",id); };
        link.SetLobby(lobby);
        if (t.Attached()) Check(link.Attach(manager.get()));
        GSMGameData initial;
        initial.mUnknownD1=t.Connector();
        Check(link.Start(initial,0));
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->startMatch=[](GameSessionManager&){ std::printf(" start");return true; };
        manager->SetTransport(transport);
        Check(manager->AddListener(1,[](auto& event){
            std::printf(" joined%u.%u",event.success,event.value);
            return true;
        }));
        Check(manager->AddListener(5,[](auto&){ std::printf(" lost");return true; }));
        adapter.hooks.createManager=[this]{ std::printf(" create");return manager.get(); };
        adapter.hooks.validate=[t](auto&){ std::printf(" validate");return t.Validate(); };
        adapter.hooks.joinedProvider=[this](auto* actor){ Check(actor==manager.get());std::printf(" provider"); };
        adapter.hooks.addVoice=[](auto& p,INetConnection& ep){
            std::printf(" voice%u.%u",p.mUnknown10,static_cast<Peer&>(ep).id);
        };
        if (t.Report()) adapter.hooks.joinResult=[](bool ok,U reason,GameSessionManager* actor) {
            gsmpending::Report(ok,reason,actor!=nullptr);
        };
        adapter.BeginJoin(GSMPlayerData{},false);
        if (t.Pending()) adapter.AddPending(host,timestamp,t.Host());
    }
    void Join(Trial t) {
        GSMGameData game;
        for (U j=0;j<2;++j) {
            auto& p=game.mPlayers.emplace(Byte(j),GSMPlayerData{})->second;
            p.mUnknown10=j?t.Local():t.Host();
            p.mUnknown28=Byte(j);
        }
        CMessage m(0x84);
        CMessageStream stream(m);
        Check(gsm_message::Writer{stream}(t.Local()));
        Check(WriteGSMGameData(stream,game,t.Mode()));
        Check(adapter.Receive(m,&host));
    }
    void Advertise(Trial t) {
        GSMPlayerData p;
        p.mUnknown10=t.Remote();
        CMessage m(0x85);
        CMessageStream stream(m);
        Check(WriteGSMPlayerData(stream,p));
        gsm_message::Writer write{stream};
        if (t.Mode()==3) Check(write(platform));
        else Check(write(addr) && write(port));
        Check(adapter.Receive(m,&host));
        if (peer.Receiver(0x6f)) {
            CMessage connect(0x6f);
            Check(peer.Dispatch(connect));
        }
    }
    void Finish(Trial t) {
        Check(adapter.Receive(CMessage(0x9d),&host));
        Check(!adapter.Receive(CMessage(0x8b),&host));
        Check(adapter.Receive(CMessage(t.Launch()?0x98:0x70),&host));
    }
    void Show(Trial t) {
        State(link.Phase(),manager->SessionState(),manager->LocalPlayer().mUnknown10,U(adapter.Pending().size()),
              adapter.PendingSince(host)==timestamp,adapter.PendingId(host)==t.Host(),
              adapter.PendingSince(peer)==timestamp,adapter.PendingId(peer)==t.Remote(),
              peer.Receiver(0x85)!=nullptr,!link.PeerSnapshot().empty());
    }
};
} // namespace gsmjoined
int main(int argc,char** argv) { return gsmjoined::Run<gsmjoined::Native>(argc,argv); }

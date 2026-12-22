#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GSMHost.h"
#include "GSMUpdate.h"
#include "GameSessionManager.h"
#include "NetConnector.h"
#include "gsmoutgoing_fixture.h"

std::uint32_t PLAT_GetTickCount() { return std::uint32_t(std::uint64_t(gsmoutgoing::now)*1000u/1024u); }
void PLAT_QueryPerformanceCounter(std::int64_t* value) { *value=gsmoutgoing::now; }
void PLAT_QueryPerformanceFrequency(std::int64_t* value) { *value=1024; }

namespace gsmoutgoing {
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
    INetConnection* Connect(std::uint64_t id) override {
        gsmoutgoing::Connect(id,0);
        return &peer;
    }
    INetConnection* Connect(std::uint32_t ip,std::uint16_t port) override {
        gsmoutgoing::Connect(ip,port);
        return &peer;
    }
};
struct Factory final : NetConnectorFactory {
    std::shared_ptr<Probe> probe=std::make_shared<Probe>();
    INetConnector* CreateTCP(uint16_t) override { std::abort(); }
    INetConnector* CreateUDP(uint16_t port,const std::weak_ptr<INetNATTraversalProvider>&) override {
        Check(!port);
        Create(false);
        return probe.get();
    }
    INetConnector* CreateSteam() override { Create(true);return probe.get(); }
};

struct Native {
    std::shared_ptr<Factory> factory=std::make_shared<Factory>();
    Peer& peer=factory->probe->peer;
    std::shared_ptr<GameSessionManager> actor=GameSessionManager::Create();
    GSMConnection link;
    GSMConnectionAdapter& adapter=link.Adapter();
    GSMHostServices host;
    explicit Native(Trial t) {
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->factory=factory;
        lobby->mode=t.Mode();
        link.SetLobby(lobby);
        if (t.Live()) factory->probe->self=factory->probe;
        if (t.Report()) {
            adapter.BeginJoin(GSMPlayerData{},true);
            link.Reset();
        }
        if (t.Busy()) Check(link.Start(GSMGameData{},0));
        if (t.Manager()) Check(link.Attach(actor.get()));
        actor->AddListener(1,[](auto& e){ Notification(e.success,e.value);return true; });
        adapter.hooks.joinResult=[](bool ok,U reason,auto* p){ Result(ok,reason,p!=nullptr); };
        adapter.hooks.leaveProvider=Leave;
        if (t.LAN()) host.address=[](auto& game,U& ip,unsigned short& port) {
            ip=U(game.mUnknown38);
            port=game.mUnknown44;
            return true;
        };
        host.ratings=std::make_shared<GSMRatings>();
        host.ratings->loaded=t.Profile();
        host.ratings->primary=t.Rating(0);
        host.ratings->alternate=t.Rating(1);
        auto user=std::make_shared<GSMUpdateServices>();
        user->playerName=[t]{ Identity();return t.Name(); };
        user->userId=[t]{ return t.User(); };
        user->acceptInvite=[t](bool flag,Byte channel,Id session,Id inviter){
            Offer(flag,channel,session,inviter);
            return t.Accept();
        };
        user->flag2E0=t.Flag();
        user->flag3C=t.Voice();
        host.user=user;
    }
    bool Join(Trial t) {
        GSMGameData game;
        game.mId=static_cast<long long>(t.Inviter(9));
        game.mUnknown08=static_cast<long long>(t.Session(3));
        game.mUnknown38=0x9876543200000000ULL+t.Address();
        game.mUnknown40=t.Host();
        game.mUnknown44=t.Port();
        game.mUnknown1A5=t.Alt();
        if (t.HasHost()) {
            auto& hostPlayer=game.mPlayers.emplace(1,GSMPlayerData{})->second;
            hostPlayer.mUnknown10=t.Host();
        }
        GSMPlayerData player;
        player.mUnknown10=1234;
        player.mUnknown24=t.Team();
        player.mUnknown28=t.Slot();
        player.mUnknown2B=true;
        return link.JoinGame(player,game,&host);
    }
    void Show() {
        auto p=link.JoiningPlayer();
        Player(Id(p.mId),p.mUnknown10,p.mUnknown2A,p.mUnknown2B,p.mUnknown08,p.mUnknown3C,p.mUnknown40.c_str());
        Options(p.mUnknown28,p.mUnknown24,Bits(p.mUnknown0C),Bits(host.ratings->primary),Bits(host.ratings->alternate));
        State(link.Phase(),link.HostId(),U(adapter.Pending().size()),adapter.PendingSince(peer)==now,
              peer.Receiver(0x6f)==&adapter,!link.Connector().expired(),adapter.CloseQueued(),actor->SessionState());
    }
    void ConnectLobby(Id id) { link.ConnectLobby(id); }
    void Send() { if (peer.Receiver(0x6f)) Check(adapter.Receive(CMessage(0x6f),&peer)); }
    void Failure() { link.FailJoin(); }
};
} // namespace gsmoutgoing
int main(int argc,char** argv) { return gsmoutgoing::Run<gsmoutgoing::Native>(argc,argv); }

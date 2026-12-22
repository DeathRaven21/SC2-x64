#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "gsmpending_fixture.h"

namespace gsmpending {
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
    void Deliver(GSMConnectionAdapter& adapter,CMessage& m) {
        if (Receiver(m.Type())) Check(Dispatch(m));
        else Check(adapter.Receive(m,this));
    }
};
struct Native {
    Peer host,peer;
    std::shared_ptr<GameSessionManager> manager;
    GSMConnection link;
    GSMConnectionAdapter& adapter=link.Adapter();
    explicit Native(Trial t) {
        peer.id=1;
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=t.Mode();
        lobby->hostId=23;
        lobby->removeVoice=[](U id){ std::printf(" voice%u",id); };
        lobby->removeProvider=[](auto&){ std::printf(" provider"); };
        link.SetLobby(lobby);
        GSMGameData game;
        for (U n=0;n<4;++n) {
            auto& p=game.mPlayers.emplace(Byte(n),GSMPlayerData{})->second;
            p.mUnknown10=n+23;
            p.mUnknown28=Byte(n);
        }
        manager=GameSessionManager::Create(game,23);
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->publish=[](auto&){ std::printf(" publish"); };
        manager->SetTransport(transport);
        Check(manager->AddListener(1,[](const GameSessionManager::Event& e){
            std::printf(" join%u.%u",e.success,e.value);
            return true;
        }));
        Check(link.Attach(manager.get()));
        if (t.Phase()==1) Check(link.Start(game,0));
        else if (t.Phase()==2) {
            GSMPlayerData player;
            player.mUnknown10=t.Player();
            adapter.BeginJoin(player,t.Report());
        }
        if (t.Installed()) adapter.hooks.joinResult=[](bool ok,U reason,GameSessionManager* manager) {
            Report(ok,reason,manager!=nullptr);
        };
        adapter.hooks.leaveProvider=[] { std::printf(" leave"); };
        adapter.hooks.validate=[t](auto&){ std::printf(" validate");return t.Accept(); };
        adapter.hooks.addVoice=[](auto& player,INetConnection& from) {
            std::printf(" add%u.%u",player.mUnknown10,static_cast<Peer&>(from).id);
        };
        link.SetPeer(23,&host);
        if (t.Duplicate()) link.SetPeer(t.Player(),&host);
        if (t.Pending()) adapter.AddPending(peer,timestamp,t.Uid()?std::optional<U>(t.Player()):std::nullopt);
    }
    void Connect(Trial) {
        CMessage connect(0x6f);
        peer.Deliver(adapter,connect);
    }
    void Request(Trial t) {
        CMessage message(Byte(t.Kind()),t.Kind()==0x83?4:0);
        if (t.Kind()==0x83) {
            U reason=t.Reason();
            std::memcpy(message.Payload(),&reason,4);
        }
        if (t.Kind()==0x86 || t.Kind()==0x87) {
            CMessageStream stream(message);
            GSMPlayerData p;
            p.mUnknown10=t.Player();
            Check(WriteGSMPlayerData(stream,p));
        }
        peer.Deliver(adapter,message);
    }
    void Disconnect(Trial) { adapter.Disconnected(peer); }
    void Show(Trial t) {
        Check(peer.Receiver(130)==peer.Receiver(199) && !peer.Receiver(200));
        auto timed=adapter.PendingSince(peer);
        auto id=adapter.PendingId(peer);
        Check(!timed || *timed==timestamp);
        Check(!id || *id==t.Player());
        auto list=adapter.Established();
        State(link.Phase(),adapter.CloseQueued(),peer.Receiver(130)!=nullptr,!adapter.Pending().empty(),
              timed.has_value(),id.has_value(),U(list.size()));
        for (auto& entry:link.PeerSnapshot()) std::printf(" p%u.%u",entry.first,entry.second==&peer);
        for (auto value:list) std::printf(" e%u",value);
    }
};
} // namespace gsmpending
int main(int argc,char** argv) { return gsmpending::Run<gsmpending::Native>(argc,argv); }

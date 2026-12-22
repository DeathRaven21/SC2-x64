#include "GSMConnectionAdapter.h"
#include "GSMConnection.h"
#include "GameSessionManager.h"
#include "gsmpeerstate_fixture.h"

namespace gsmpeerstate {
using namespace Moho;
struct Peer final : INetConnection {
    U id=0;
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& message) override {
        std::printf(" to%u",id);
        gsmreceive::Sent(message.Data(),message.Size());
    }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override { std::printf(" disconnect%u",id); }
    std::uint64_t SteamId() const override { return 0; }
};

struct Native {
    Peer peers[3];
    std::shared_ptr<GameSessionManager> manager;
    GSMConnection link;
    GSMConnectionAdapter& adapter=link.Adapter();
    explicit Native(Trial t) {
        GSMGameData game;
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->hostId=t.Host();
        lobby->removeVoice=[](U id){ std::printf(" voice%u",id); };
        lobby->removeProvider=[](auto&){ std::printf(" provider"); };
        link.SetLobby(lobby);
        for (U n:{2,0,1}) {
            U id=23+n;
            auto& p=game.mPlayers.emplace(Byte(n),GSMPlayerData{})->second;
            p.mUnknown10=id;
            p.mUnknown28=Byte(n);
            p.mUnknown24=n+1;
            peers[n].id=id;
            link.SetPeer(id,&peers[n]);
        }
        manager=GameSessionManager::Create(game,23);
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->publish=[](auto&){ std::printf(" publish"); };
        manager->SetTransport(transport);
        if (t.Attached()) Check(link.Attach(manager.get()));
    }
    void Introduce(bool response) { Check(adapter.Introduce(peers[1],response)); }
    void Failure(U id) { adapter.SendFailure(id); }
    void Announce() { adapter.SendConnections(); }
    void Receive(U type,const void* data,U size) {
        CMessage message(Byte(type),size);
        std::memcpy(message.Payload(),data,size);
        Check(adapter.Receive(message,&peers[1]));
    }
    std::set<U> ReadRow(U id) { return adapter.Connections(id); }
    void NetworkTest(const U* settings) {
        float args[2];
        std::memcpy(args,settings,sizeof args);
        adapter.BeginNetworkTest(args[0],args[1]);
    }
    void ShowSettings() {
        auto result=adapter.TestSettings();
        U bits;
        std::memcpy(&bits,&result.duration,sizeof bits);
        std::printf(" test%x.%u",bits,result.messagesPerSecond);
    }
    void ShowPeers() {
        for (auto& entry:link.PeerSnapshot()) std::printf(" peer%u",entry.first);
    }
};
} // namespace gsmpeerstate
int main(int argc,char** argv) { return gsmpeerstate::Run<gsmpeerstate::Native>(argc,argv); }

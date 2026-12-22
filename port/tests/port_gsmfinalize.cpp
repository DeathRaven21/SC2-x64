#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "Message.h"
#include "gsmfinalize_fixture.h"

namespace gsmfinalize {
using namespace Moho;
struct Peer final : INetConnection {
    U id=0;
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return Ping(id); }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& message) override { Sent(id,message.Data(),message.Size()); }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override {}
    std::uint64_t SteamId() const override { return 0; }
};
struct Native {
    Peer peers[3];
    GSMConnection link;
    std::shared_ptr<GameSessionManager> manager;
    explicit Native(Trial t) {
        GSMGameData game;
        game.mUnknown1B4=t.Ready();
        for (U j=0;j<3;++j) {
            auto& p=game.mPlayers.emplace(Byte(j),GSMPlayerData{})->second;
            p.mUnknown10=11+j;
            p.mUnknown28=Byte(j);
            p.mUnknown2A=t.Human(j);
            p.mUnknown2E=t.Final(j);
        }
        manager=GameSessionManager::Create(game,11);
        manager->AddListener(7,[](auto&){ Changed();return true; });
        if (t.Attached()) Check(link.Attach(manager.get()));
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=t.Mode();
        lobby->publishProvider=[](auto& g){ std::printf(" publish%zu",g.mPlayers.size()); };
        link.SetLobby(lobby);
        if (t.Phase()) Check(link.Start(GSMGameData{},0));
        if (t.Phase()==4) Check(link.AnnounceLaunch());
        if (t.Phase()==2) link.Adapter().BeginJoin(GSMPlayerData{},false);
        for (U j=0;j<t.Count();++j) {
            peers[j].id=11+j;
            link.SetPeer(11+j,&peers[j]);
        }
    }
    void CheckLock() { Check(link.Acknowledge() && link.Acknowledge()); }
    U Latency(U id) { return Bits(link.PeerLatency(id)); }
    void Request() { Check(link.RequestFinalization()); }
    void Cancel(Trial t) {
        GSMPlayerData p;
        p.mUnknown10=t.Target();
        p.mUnknown2E=true;
        link.CancelFinalization(p);
    }
    void Show() {
        auto game=manager->CopyGame();
        std::printf(" =%u.%u",link.Phase(),game->mUnknown1B4);
        for (auto& entry:game->mPlayers) std::printf(".%u",entry.second.mUnknown2E);
    }
};
} // namespace gsmfinalize

int main(int argc,char** argv) { return gsmfinalize::Run<gsmfinalize::Native>(argc,argv); }

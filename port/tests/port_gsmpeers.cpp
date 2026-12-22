#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "Message.h"
#include "gsmpeers_fixture.h"

namespace gsmpeertest {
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
    void Disconnect() override { std::printf(" disconnect%u",id); }
    std::uint64_t SteamId() const override { return 0; }
};
struct Native {
    Trial t;
    Peer peers[3];
    GSMGameData game;
    GSMPlayerData player;
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    std::shared_ptr<GameSessionManager> s;
    explicit Native(Trial input):t(input) {
        game.mId=12345;
        game.mUnknown14=t.i;
        game.mUnknown25=3;
        for (U i=0;i<3;++i) {
            auto& p=game.mPlayers.emplace(Byte(i),GSMPlayerData{})->second;
            p.mUnknown10=11+i;
            p.mUnknown28=Byte(i);
            p.mUnknown2A=true;
        }
        player.mUnknown10=t.Target();
        player.mUnknown28=Byte(t.Target()-11);
        player.mUnknown24=125;
        s=GameSessionManager::Create(game,11);
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=t.Mode();
        lobby->hostId=t.Host();
        lobby->removeVoice=[](U id){ std::printf(" voice%u",id); };
        lobby->removeProvider=[](const auto& p){ std::printf(" remove%u",p.mUnknown10); };
        lobby->publishProvider=[](const auto& g){ std::printf(" publish%zu",g.mPlayers.size()); };
        link->SetLobby(lobby);
        for (U i=0;i<t.Count();++i) {
            peers[i].id=11+i;
            link->SetPeer(peers[i].id,&peers[i]);
        }
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        s->SetTransport(transport);
        Check(link->Attach(s.get()));
        Check(s->AddListener(7,[](const auto&) { std::printf(" changed");return true; }));
        Check(s->AddListener(4,[](const auto& e) {
            std::printf(" removed%u.%u",e.player->mUnknown10,e.value);return true;
        }));
    }
    bool Step(U n) {
        switch (n) {
        case 0:return link->SendTrim(player);
        case 1:return link->SendPlayer(player,t.Source());
        case 2:return link->SendGame(game,t.Source());
        case 3:return link->Publish(game);
        case 4:return link->Remove(player,t.Reason());
        case 5:return link->SendObserve(player);
        default:return link->Remove(player,t.Reason());
        }
    }
    void Show() {
        auto g=s->CopyGame();
        std::printf(" %zu.%u.%zu",g->mPlayers.size(),g->mUnknown25,link->PeerSnapshot().size());
    }
};
} // namespace gsmpeertest
int main(int argc,char** argv) { return gsmpeertest::Run<gsmpeertest::Native>(argc,argv); }

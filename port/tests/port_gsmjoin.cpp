#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "gsmjoin_fixture.h"

namespace gsmjoin {
using namespace Moho;
struct Peer final : INetConnection {
    U id=0;
    U Address() const override { return gsmjoin::Address(id); }
    unsigned short Port() const override { return gsmjoin::Port(id); }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& message) override { Sent(id,message.Data(),message.Size()); }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override { std::printf(" drop%u",id); }
    std::uint64_t SteamId() const override { return PlatformId(id); }
};
static void Added(const GSMPlayerData& p) {
    Player(p.mUnknown10,p.mUnknown24,p.mUnknown28,p.mUnknown35);
}
struct Native {
    Peer peers[6];
    std::shared_ptr<GameSessionManager> manager;
    GSMConnection link;
    GSMConnectionAdapter& adapter=link.Adapter();
    explicit Native(Trial t) {
        for (U n=0;n<6;++n) peers[n].id=n;
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=t.Mode();
        lobby->publishProvider=[](const auto& game) { std::printf(" publish%u",U(game.mPlayers.size())); };
        link.SetLobby(lobby);

        GSMGameData game;
        game.mId=t.Id();
        game.mUnknown08=t.Id()+1;
        game.mUnknown10=t.CheckFirst();
        game.mUnknown1B7=t.CheckSecond();
        game.mUnknown24=Byte(t.Limit());
        game.mUnknown25=Byte(t.Count());
        game.mUnknown80=8;
        for (U j=0;j<t.Count();++j) {
            auto& p=game.mPlayers.emplace(Byte(j),GSMPlayerData{})->second;
            p.mUnknown10=t.Existing(j);
            p.mUnknown28=p.mUnknown35=Byte(j);
            p.mUnknown2A=true;
            if (j) link.SetPeer(t.Existing(j),&peers[j]);
        }
        if (t.Case()==3 && t.Count()==1) link.SetPeer(t.Existing(1),&peers[1]);
        manager=GameSessionManager::Create(game,0);
        Check(manager->AddListener(12,[t](auto& event){
            auto& p=event.admission->candidate;
            p.mUnknown24=5;
            return Gate(p.mUnknown10,event.admission->reason,t.Case()!=6);
        }));
        Check(manager->AddListener(2,[](auto& event){ Added(*event.player);return true; }));
        Check(manager->AddListener(7,[](auto&){ std::printf(" changed");return true; }));
        Check(link.Attach(manager.get()));
        if (t.Case()==1) adapter.BeginJoin(GSMPlayerData{},false);
        else Check(link.Start(game,0));
        adapter.hooks.providerReady=[t]{ return t.Case()!=2; };
        adapter.hooks.leaveProvider=[] { std::printf(" leave"); };
        adapter.hooks.validate=[t](auto&){ std::printf(" validate");return t.Case()!=8; };
        adapter.hooks.addVoice=[](auto& p,INetConnection& endpoint) {
            std::printf(" add%u.%u",p.mUnknown10,static_cast<Peer&>(endpoint).id);
        };
        adapter.hooks.joinResult=[](bool ok,U reason,GameSessionManager* s) {
            gsmpending::Report(ok,reason,s!=nullptr);
        };
        if (t.Case()!=0) adapter.AddPending(peers[5],timestamp,10);
    }
    void Join(Trial t) {
        CMessage m(0x82);
        {
            GSMPlayerData p;
            p.mUnknown10=t.Candidate();
            p.mUnknown08=t.CheckFirst()!=(t.Case()==4);
            p.mUnknown3C=t.CheckSecond()!=(t.Case()==5);
            p.mUnknown40=t.Name();
            CMessageStream stream(m);
            Check(WriteGSMPlayerData(stream,p));
        }
        Check(adapter.Receive(m,&peers[5]));
    }
    void Show() {
        auto game=manager->CopyGame();
        std::printf(" result%u.%u.%u.%u.%u",link.Phase(),U(link.PeerSnapshot().size()),
                    U(adapter.Pending().size()),U(adapter.Established().size()),U(game->mPlayers.size()));
        for (auto& entry:game->mPlayers) Added(entry.second);
    }
};
} // namespace gsmjoin
int main(int argc,char** argv) { return gsmjoin::Run<gsmjoin::Native>(argc,argv); }

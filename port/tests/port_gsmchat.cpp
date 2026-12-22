#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GSMGameMessage.h"
#include "GSMMessageFields.h"
#include "GameSessionManager.h"
#include "ClientManager.h"
#include "gsmchat_fixture.h"

namespace gsmchat {
using namespace Moho;
struct Endpoint final : INetConnection {
    U id=0;
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& m) override { Sent(id,m.Data(),U(m.Size())); }
    void CloseSend() override { Check(false); }
    std::string AddressString() const override { return {}; }
    void Disconnect() override {}
    std::uint64_t SteamId() const override { return 0; }
};
struct Native {
    Endpoint wires[3],peers[3];
    std::unique_ptr<IClientManager> clients=CreateClientManager(4,1,true);
    std::shared_ptr<GSMConnection> owner=std::make_shared<GSMConnection>();
    GSMConnection& link=*owner;
    std::shared_ptr<GameSessionManager> manager;
    explicit Native(Trial t) {
        clients->AddLocal("local",0,71,1);
        for (U j=0;j<3;++j) {
            wires[j].id=peers[j].id=72+j;
            clients->AddNet("remote",1+j,72+j,11+j,wires[j]);
        }
        GSMGameData game;
        for (U j=0;j<5;++j) {
            auto& p=game.mPlayers.emplace(t.Slot(j),GSMPlayerData{})->second;
            p.mUnknown10=71+j;
            p.mUnknown24=t.Team(j);
            p.mUnknown28=t.Slot(j);
            if (!j) p.mUnknown40=t.PlayerName();
        }
        manager=GameSessionManager::Create(game,71);
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=owner;
        manager->SetTransport(transport);
        if (t.HasManager()) Check(link.Attach(manager.get()));
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=2;
        lobby->hostId=72;
        link.SetLobby(lobby);
        if (t.Phase()) Check(link.Start(GSMGameData{},0));
        if (t.Phase()==4) Check(link.AnnounceLaunch());
        auto& adapter=link.Adapter();
        if (t.Phase()==2 || t.Phase()==3) adapter.BeginJoin(GSMPlayerData{},false);
        if (t.Phase()==3) {
            adapter.AddPending(peers[0],3072);
            CMessage m(0x84);
            CMessageStream out(m);
            Check(gsm_message::Writer{out}(71u) && WriteGSMGameData(out,game,2));
            Check(adapter.Receive(m,&peers[0]));
        }
        Check(link.Phase()==t.Phase());
        for (U j=0;j<t.Peers();++j) link.SetPeer(72+j,&peers[j]);
    }
    bool Send(Trial t,const char* text) {
        std::function<IClientManager*()> get;
        if (t.Active()) get=[&,t]{ Request();return t.HasClients()?clients.get():nullptr; };
        if (t.Wrapper()) return manager->SendChat(t.Channel(),text,get);
        return link.SendChat(text,t.Channel(),get);
    }
    bool Direct(U target,const char* text) { return link.SendChatTo(target,text); }
};
} // namespace gsmchat

int main(int argc,char** argv) { return gsmchat::Run<gsmchat::Native>(argc,argv); }

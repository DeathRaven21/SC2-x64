#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "GSMGameMessage.h"
#include "GSMPlayerMessage.h"
#include "GameSessionManager.h"
#include "gsmreceive_fixture.h"

namespace gsmreceive {
using namespace Moho;
struct Peer final : INetConnection {
    U Address() const override { return 0; }
    unsigned short Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage& message) override { Sent(message.Data(),message.Size()); }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override {}
    std::uint64_t SteamId() const override { return 0; }
};
static GSMPlayerData Player(Trial t,U slot,bool changed) {
    GSMPlayerData player;
    player.mUnknown10=23+slot;
    player.mUnknown24=changed?7:slot+1;
    player.mUnknown28=Byte(slot);
    player.mUnknown2A=!slot || t.Human();
    return player;
}
static GSMGameData Game(Trial t,bool changed) {
    GSMGameData game;
    game.mUnknown14=t.Option(changed);
    game.mUnknown40=23;
    game.mUnknown25=t.Human()?2:1;
    for (U slot=0;slot<2;++slot) game.mPlayers.emplace(Byte(slot),Player(t,slot,changed));
    return game;
}
struct Native {
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    std::shared_ptr<GameSessionManager> manager;
    GSMConnectionAdapter adapter{*link};
    Peer peer;
    explicit Native(Trial t):manager(GameSessionManager::Create(Game(t,false),23)) {
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=t.Mode();
        if (t.Provider()) lobby->launchProvider=[] { std::printf(" provider"); };
        link->SetLobby(lobby);
        if (t.Attached()) Check(link->Attach(manager.get()));
        if (t.Hosting()) Check(link->Start(Game(t,false),0));
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        transport->publish=[](auto&){ std::printf(" publish"); };
        transport->remove=[](auto& p,U reason){ std::printf(" remove%u.%u",p.mUnknown10,reason); };
        transport->startMatch=[this](GameSessionManager&) {
            std::printf(" start%u",link->Phase());
            return true;
        };
        manager->SetTransport(transport);
        for (int kind:{4,6,7,8,11}) {
            Check(manager->AddListener(kind,[](const GameSessionManager::Event& e) {
                switch (e.kind) {
                case 4:std::printf(" removed%u.%u",e.player->mUnknown10,e.value);break;
                case 6:std::printf(" state6");break;
                case 7:std::printf(" changed");break;
                case 8:Chat(e.player->mUnknown10,e.value,e.text.c_str());break;
                case 11:std::printf(" reason%u",e.value);break;
                }
                return true;
            }));
        }
        peer.Register(0x6f,0x9e,adapter);
    }
    void Process(Trial t) {
        CMessage message(t.Type());
        {
            CMessageStream stream(message);
            if (t.Player()) Check(WriteGSMPlayerData(stream,Player(t,t.Slot(),true)));
            if (t.Type()==0x93 || t.Type()==0x8c) Check(WriteGSMGameData(stream,Game(t,true),t.Mode()));
            t.Tail([&](Byte b){stream.PutByte(b);});
        }
        Check(peer.Dispatch(message));
        auto game=manager->CopyGame();
        std::printf(" result%u.%u",link->Phase(),game->mUnknown14);
        for (auto& entry:game->mPlayers) {
            auto& p=entry.second;
            Slot(p.mUnknown10,p.mUnknown24,p.mUnknown2D,p.mUnknown2E);
        }
    }
};
} // namespace gsmreceive
int main(int argc,char** argv) {
    return gsmreceive::Run<gsmreceive::Native>(argc,argv);
}

#include "scgamestarts_fixture.h"
#include "../src/moho/SCGameSessionManager.h"
#include "../src/moho/GSMConnection.h"
#include "../src/moho/Message.h"

namespace scgamestarts {
using namespace Moho;
struct Native {
    std::shared_ptr<SCGameSessionManager> manager;
    static void Print(const GSMGameData& game) {
        std::printf(" game%u",U(game.mUnknown1B4));
        for (const auto& item:game.mPlayers)
            Player(item.first,item.second.mUnknown10,item.second.mUnknown35);
    }
    explicit Native(Trial t) {
        SCGameSessionHost host;
        host.ticks=[] { return 1; };
        host.random=Draw;
        manager=SCGameSessionManager::Create(host);
        GSMGameData game;
        game.mUnknown40=11;
        game.mUnknown1A0=3;
        game.mUnknown80=Byte(t.Spots());
        game.mUnknown1B4=t.Finalized();
        game.mSpawn=t.Spawn();
        for (U j=0;j<t.Count();++j) {
            auto& p=game.mPlayers.emplace(t.Slot(j),GSMPlayerData{})->second;
            p.mUnknown10=11+j;
            p.mUnknown28=t.Slot(j);
            p.mUnknown2A=t.Human(j);
            p.mUnknown2B=(j%3==2);
            p.mUnknown35=t.Start(j);
        }
        if (t.Active()) {
            GSMPlayerData owner;
            owner.mUnknown10=11;
            manager->Host(game,owner);
        }
        manager->UpdateGame(game);
        auto transport=std::make_shared<GameSessionManager::Transport>();
        auto link=transport->connection=std::make_shared<GSMConnection>();
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->recipients[11]=[this](const CMessage& msg) {
            Check(!msg.PayloadSize() && msg.Type()==0x95);
            Finalize(manager->CopyGame()->mUnknown1B4);
        };
        link->SetLobby(lobby);
        transport->publish=[](const GSMGameData& game) { std::printf(" publish");Print(game); };
        if (t.Attached()) Check(link->Attach(manager.get()));
        manager->SetTransport(transport);
    }
    void CanLaunch() {
        std::string reason="previous";
        GameSessionManager& base=*manager;
        bool allowed=base.CanLaunch(reason);
        Report(allowed,reason.c_str());
    }
    bool Launch() {
        GameSessionManager& base=*manager;
        return base.Launch();
    }
    void Dump() {
        std::printf(" active%u",U(manager->Launching()));
        Print(*manager->CopyGame());
    }
    static void Shuffle(std::vector<int>& values) {
        SCGameSessionManager::ShuffleStarts(values,Draw);
    }
};
} // namespace scgamestarts
int main(int argc,char** argv) { return scgamestarts::Run<scgamestarts::Native>(argc,argv); }

#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "Message.h"
#include "gsmlaunch_fixture.h"

namespace gsmlaunch {
using namespace Moho;
struct Native {
    Trial t;
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    std::shared_ptr<GameSessionManager> session;
    explicit Native(Trial input):t(input) {
        GSMGameData game;
        game.mUnknown40=t.Owner();
        for (U n=0;n<t.Count();++n) {
            auto& p=game.mPlayers.emplace(Byte(n),GSMPlayerData{})->second;
            p.mUnknown10=t.Id(n);
            p.mUnknown2A=t.Human(n);
            p.mUnknown2B=t.Observer(n);
            p.mUnknown2D=t.Ready(n);
            p.mUnknown2E=t.Finalized(n);
            p.mUnknown40=t.Name(n);
        }
        session=t.Active()?GameSessionManager::Create(game,29):GameSessionManager::Create();
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=t.Mode();
        if (t.Provider()) lobby->launchProvider=[] { std::printf(" provider"); };
        for (U n=0;n<t.Count();++n) if (t.Row(n)) {
            auto& set=lobby->connections[t.Id(n)];
            for (U m=0;m<t.Count();++m) if (t.Connected(n,m)) set.insert(t.Id(m));
        }
        for (U n=0;n<t.Sends();++n)
            lobby->recipients[t.Id(n)]=[n](const CMessage& msg) {
                Sent(n,reinterpret_cast<const Byte*>(msg.Data()),msg.Size());
            };
        link->SetLobby(lobby);
        if (t.Attached()) Check(link->Attach(session.get()));
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        transport->startMatch=[this](GameSessionManager& current) {
            Check(&current==session.get());
            std::printf(" start%u",link->Phase());
            return t.Result();
        };
        session->SetTransport(transport);
    }
    void Run() {
        auto inspect=[&](auto fn) {
            std::string reason;
            bool ok=((*link).*fn)(reason);
            Report(ok,reason.c_str());
        };
        inspect(&GSMConnection::CheckConnections);
        inspect(&GSMConnection::CheckReady);
        inspect(&GSMConnection::CheckFinalized);
        inspect(&GSMConnection::CanLaunch);
        std::string reason="old";
        bool valid=session->CanLaunch(reason);
        Report(valid,reason.c_str());
        bool ok=t.Plain()?session->Launch():session->Launch(t.Force());
        std::printf(" returned%d.%u",ok,link->Phase());
    }
};
} // namespace gsmlaunch
int main(int argc,char** argv) { return gsmlaunch::Run<gsmlaunch::Native>(argc,argv); }

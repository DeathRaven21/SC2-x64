#include "skirmishtransport_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/GSMConnection.h"
#include "../src/moho/Message.h"

namespace skirmishtransport {
using namespace Moho;
struct Native {
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    std::shared_ptr<GameSessionManager> session;
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    ui::Scene scene;
    ui::Element label;
    Native() {
        GSMGameData game;
        auto& local=game.mPlayers.emplace(0,GSMPlayerData{})->second;
        local.mUnknown10=trial.Id();
        local.mUnknown40=trial.Player();
        local.mUnknown2A=true;
        session=GameSessionManager::Create(game,trial.Id());
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        transport->startMatch=[this](GameSessionManager& manager) {
            Check(&manager==session.get());
            return Start();
        };
        session->SetTransport(transport);
        Check(link->Attach(session.get()));
        auto env=std::make_shared<GSMConnection::Lobby>();
        env->mode=2;
        for (U i=0;i<trial.Count();++i) {
            U id=trial.Id()+i+1;
            env->recipients[id]=[id](const CMessage& message) { Sent(id,message.Data(),message.Size()); };
        }
        link->SetLobby(env);
        Check(link->Start(GSMGameData{},0));
        host.session=session.get();
        host.localize=Localize;
        host.currentSession=[this](auto* current) { return link->IsCurrent(current); };
        host.scrollBottom=[](ui::Element& e) { Label(e.style.text.c_str()); };
        label.name="label_chat_area";
        if (trial.Label()) scene.AddLayer(label);
        lobby.menu=&scene;
    }
    void Chat() { lobby.SubmitChat(trial.Text()); }
    void Change() { lobby.AnnounceOption(trial.Option(),trial.Value()); }
    void Launch() {
        lobby.launchPending=true;
        lobby.Update(0.f);
        Check(!lobby.launchPending);
    }
};
} // namespace skirmishtransport
int main(int argc,char** argv) {
    return skirmishtransport::Run<skirmishtransport::Native>(argc,argv);
}

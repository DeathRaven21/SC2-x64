#include "FrontendHosting.h"
#include "GSMConnection.h"
#include "SessionExit.h"
#include "UIFrontEnd.h"
#include <utility>

namespace Moho {
namespace {
using Manager=GameSessionManager;

Manager::Listener GameEnded(std::weak_ptr<FrontendSession> sessions,
                            std::weak_ptr<FrontendSummaryState> summary) {
    return [sessions,summary](const Manager::Event&) {                         // 0xca7520
        if (auto slot=sessions.lock()) if (auto* manager=slot->Current())
            manager->CheckListener(Manager::Event::GameEnded,GameEnded(sessions,summary));
        if (auto state=summary.lock()) {
            state->gameEnded=true;
            state->pending=true;
        }
        return true;
    };
}
} // namespace

bool FrontendHosting::Launch(std::shared_ptr<Manager> manager,unsigned flags) {
    if (!manager) return false;
    manager->SetTransport(host.transport);
    auto sessions=front.sessions;
    sessions->Set(std::move(manager));
    auto* current=sessions->Stored();
    // A prepared session listens before startup and again after the menu
    // closes. Both registrations remain in the game's callback list.
    if (flags) current->AddListener(Manager::Event::GameEnded,GameEnded(sessions,host.summary));
    if (!current->StartHostedGame(flags)) {
        sessions->Close();
        return false;
    }
    if (host.activateMain) host.activateMain(false);
    front.SetActive(false);
    if (host.controller && host.focus) host.focus(nullptr);
    if (auto* selected=sessions->Current())
        selected->AddListener(Manager::Event::GameEnded,GameEnded(sessions,host.summary));
    return true;
}

bool FrontendHosting::StartPrepared(SessionExit& exit,std::shared_ptr<Manager> manager) {
    exit.Request(0,true);
    front.sessions->connection->SetMode(3,host.player.platform);
    return Launch(std::move(manager),1);
}

bool FrontendHosting::StartOffline(SessionExit& exit,const std::string& id,
                                   const std::string& scenario,std::shared_ptr<Manager> manager) {
    exit.Request(0,true);
    front.sessions->connection->SetMode(3,host.player.platform);
    if (!manager) {
        FrontendSessionArgs args;
        args.mUnknown00=id.c_str();
        args.mUnknown57=true;
        manager=Create();
        if (!manager) return false;
        GSMGameData game;
        Configure(game,args,false,id,scenario);
        GSMPlayerData player;
        LocalPlayer(player);
        manager->Host(game,player);
    }
    return Launch(std::move(manager),0);
}
} // namespace Moho

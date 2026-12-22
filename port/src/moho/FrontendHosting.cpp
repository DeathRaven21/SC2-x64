#include "FrontendHosting.h"
#include "GSMConnection.h"
#include "GSMHost.h"
#include "UIFrontEnd.h"
#include "gpg/Time.h"

namespace Moho {
FrontendHosting::FrontendHosting(UIFrontEnd& menu,FrontendHostingServices& services)
    : front(menu),host(services) {
    if (!host.transport) host.transport=std::make_shared<GameSessionManager::Transport>();
    auto& link=front.sessions->connection;
    if (host.transport->connection) link=host.transport->connection;
    else {
        if (!link) link=std::make_shared<GSMConnection>();
        host.transport->connection=link;
    }
}

unsigned FrontendHosting::Ticks() const {
    if (host.elapsedTicks) return host.elapsedTicks();
    auto* start=gpg::time::GetStartTicks();
    return unsigned(gpg::time::GetTicks())-unsigned(*start);
}

void FrontendHosting::Configure(GSMGameData& game,const FrontendSessionArgs& args,bool multiplayer,
                                const std::string& id,const std::string& scenario) {
    game.mUnknown84=args.mUnknown00;
    game.mUnknown17C=args.mUnknown54;
    game.mUnknown180=args.mUnknown1C;
    game.mUnknown1A5=args.mUnknown56;
    game.mUnknown19C=args.mUnknown55;
    game.mUnknown160=args.mUnknown38;
    game.mUnknown1A0=args.mUnknown58;
    game.mUnknown44=1000;
    game.mUnknown24=8;
    game.mUnknownDC=false;
    game.mUnknown40=0;
    game.mUnknownD1=multiplayer;
    game.mUnknownBC=Ticks();
    game.mUnknown48=id.c_str();
    game.mUnknown64=scenario.c_str();
    game.mUnknownD4=-1;
    game.mUnknownDD=args.mUnknown57;
}

void FrontendHosting::LocalPlayer(GSMPlayerData& player) {
    player.mUnknown2A=true;
    player.mUnknown40=host.player.Name();
    player.mUnknown10=0;
    player.mUnknown2B=false;
}

std::shared_ptr<GameSessionManager> FrontendHosting::Create() {
    auto manager=host.create?host.create():GameSessionManager::Create();
    if (manager) manager->SetTransport(host.transport);
    return manager;
}

bool FrontendHosting::Begin(const FrontendSessionArgs& args,bool multiplayer,
                            const std::string& id,const std::string& scenario) {
    auto& sessions=*front.sessions;
    if (sessions.Current()) return true;
    sessions.Set(Create());
    auto* manager=sessions.Stored();
    if (!manager) return false;
    sessions.ListenForHost();
    GSMGameData game;
    Configure(game,args,multiplayer,id,scenario);
    GSMPlayerData player;
    LocalPlayer(player);
    player.mId=host.player.userID?host.player.userID():0;
    auto& services=host.transport->host;
    player.mUnknown0C=GetLobbyRating(game,host.player.platform && services?services->ratings.get():nullptr);
    const bool ok=host.begin?host.begin(*manager,game,player):manager->BeginHost(game,player);
    if (!ok) sessions.Close();
    return ok;
}

bool FrontendHosting::OpenPlatform(const FrontendSessionArgs& args,bool multiplayer,
                                   const std::string& id,const std::string& scenario) {
    if (!host.player.platform) return false;
    front.sessions->connection->SetMode(3,host.player.platform);
    return Begin(args,multiplayer,id,scenario);
}

bool FrontendHosting::OpenLAN(const std::string& id,const std::string& scenario) {
    front.sessions->connection->SetMode(1,host.player.platform);
    FrontendSessionArgs args;
    args.mUnknown00="LanGame";
    return Begin(args,true,id,scenario);
}

bool FrontendHosting::OpenNamed(const std::string& id,const std::string& scenario) {
    front.sessions->connection->SetMode(3,host.player.platform);
    FrontendSessionArgs args;
    args.mUnknown00=id.c_str();
    args.mUnknown57=true;
    return Begin(args,false,id,scenario);
}

bool FrontendHosting::OpenSinglePlayer(const std::string& id,const std::string& scenario) {
    front.sessions->connection->SetMode(3,host.player.platform);
    FrontendSessionArgs args;
    args.mUnknown00="SingleplayerGame";
    return Begin(args,false,id,scenario);
}

bool FrontendHosting::OpenSession(const FrontendSessionArgs& args,int mode) {
    auto* map=host.lastScenario?host.lastScenario():nullptr;
    if (!map) return false;
    bool ok=mode==2?OpenPlatform(args,true,map->id,map->scenario)
                   :OpenSinglePlayer(map->id,map->scenario);
    if (ok) return true;
    if (host.controller && host.focus) host.focus(&front.layer);
    if (auto* session=front.sessions->Current()) session->RequestTrim();
    front.SetActive(true);
    return false;
}
} // namespace Moho

#include "FrontendHosting.h"
#include "GSMConnection.h"
#include "GSMHost.h"
#include "UIFrontEnd.h"
#include "fronthosting_fixture.h"

namespace fronthosting {
using namespace Moho;
static bool Begin(GameSessionManager& session,const GSMGameData& game,GSMPlayerData& player) {
    Check(session.Listeners(GameSessionManager::Event::HostResult).size()==1);
    Check(!game.mUnknownDC && !game.mUnknown40 && game.mPlayers.empty());
    Data(game.mUnknown48.c_str(),game.mUnknown64.c_str(),game.mUnknown84.c_str(),
         game.mUnknown180.c_str(),game.mUnknown160.c_str(),game.mUnknown24,game.mUnknown44,
         game.mUnknownBC,game.mUnknownD1,game.mUnknownD4,game.mUnknown17C,game.mUnknown19C,
         game.mUnknown1A5,game.mUnknownDD,game.mUnknown1A0);
    Player(player.mUnknown40.c_str(),player.mId,player.mUnknown10,player.mUnknown2A,
           player.mUnknown2B,player.mUnknown0C);
    return !Reject();
}
struct Native {
    UIFrontEnd front;
    FrontendHostingServices host;
    std::shared_ptr<GSMConnection> connection=std::make_shared<GSMConnection>();
    std::shared_ptr<GSMRatings> ratings=std::make_shared<GSMRatings>();
    SkirmishSetup::Map map;
    FrontendSessionArgs args;
    Native() {
        host.controller=Controller();
        host.player.platform=Platform();
        if (Identity()) host.player.userID=User;
        host.player.displayName=Display;
        host.elapsedTicks=Elapsed;
        host.focus=[this](ui::Element* e) { Check(e==&front.layer);Focus(); };
        host.create=[] { Created();return GameSessionManager::Create(); };
        host.begin=[this](auto& manager,const auto& game,auto& player) {
            Check(front.sessions->Stored()==&manager && connection->Attach(&manager));
            return Begin(manager,game,player);
        };
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=InitialMode();
        connection->SetLobby(lobby);
        host.transport=std::make_shared<GameSessionManager::Transport>();
        host.transport->connection=connection;
        host.transport->trimPlayers=[](const auto&) { Trim(); };
        host.transport->host=std::make_shared<GSMHostServices>();
        ratings->loaded=Ready();
        ratings->primary=Value(0);
        ratings->alternate=Value(1);
        if (Profile()) host.transport->host->ratings=ratings;
        if (Existing()) {
            auto existing=GameSessionManager::Create();
            existing->SetTransport(host.transport);
            front.sessions->Set(existing);
            Check(connection->Attach(existing.get()));
        }
        map.id=MapID();
        map.scenario=Scenario();
        host.lastScenario=[this] { return HasScenario()?&map:nullptr; };
        args={Name(),Description(),Detail(),Flag(0),Flag(1),Flag(2),Flag(3),Input()};
    }
    void Run() {
        FrontendHosting setup(front,host);
        bool ok;
        switch (Operation()) {
            case 0:ok=setup.Begin(args,Multiplayer(),MapID(),Scenario());break;
            case 1:ok=setup.OpenPlatform(args,Multiplayer(),MapID(),Scenario());break;
            case 2:ok=setup.OpenLAN(MapID(),Scenario());break;
            case 3:ok=setup.OpenNamed(MapID(),Scenario());break;
            case 4:ok=setup.OpenSinglePlayer(MapID(),Scenario());break;
            default:ok=setup.OpenSession(args,Mode());break;
        }
        Inspect(ok,front.sessions->Stored(),connection->HasSession(),front.Active(),connection->Mode(),
                ratings->primary,ratings->alternate);
    }
};
} // namespace fronthosting
int main(int argc,char** argv) { return fronthosting::Run<fronthosting::Native>(argc,argv); }

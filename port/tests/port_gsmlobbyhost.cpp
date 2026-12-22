#include "GameSessionManager.h"
#include "GSMHost.h"
#include "GSMUpdate.h"
#include "GSMConnectionAdapter.h"
#include "DiskBootstrap.h"
#include "NetConnector.h"
#include "gsmlobbyhost_fixture.h"

namespace gsmlobbyhost {
using namespace Moho;
struct Connector final : CNetNullConnector {
    std::weak_ptr<INetConnector> self;
    std::weak_ptr<INetConnector> Self() const override { return self; }
};
struct Factory final : NetConnectorFactory {
    std::shared_ptr<Connector> connector=std::make_shared<Connector>();
    INetConnector* CreateTCP(uint16_t) override { std::abort(); }
    INetConnector* CreateUDP(uint16_t,const std::weak_ptr<INetNATTraversalProvider>&) override { std::abort(); }
    INetConnector* CreateSteam() override { Open();return connector.get(); }
};
struct Native {
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto prefix:{"/lua","/maps"}) DISK_GetFileSystem()->AddSearchPath(dir,prefix,true);
    }
    ~Native() { DISK_SetFileSystem({}); }
    void Step(Input input) {
        Trial t{input};
        auto link=std::make_shared<GSMConnection>();
        auto factory=std::make_shared<Factory>();
        if (t.Live()) factory->connector->self=factory->connector;
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=3;
        lobby->factory=factory;
        lobby->closeSteam=Closed;
        link->SetLobby(lobby);
        auto host=std::make_shared<GSMHostServices>();
        auto user=std::make_shared<GSMUpdateServices>();
        user->playerName=[] { return "host-player"; };
        user->acceptInvite=[](bool invite,Byte channel,Id session,Id id) {
            Joined(invite,channel,session,id);
            return true;
        };
        host->user=user;
        auto transport=std::make_shared<GameSessionManager::Transport>();
        transport->connection=link;
        transport->host=host;
        GSMGameData game;
        game.mUnknown64="/maps/lobby.lua";
        game.mUnknown48="lobby";
        game.mUnknown80=77;
        game.mId=0x1245678000000189ll;
        game.mUnknown08=0x4e5100000000ll+input.i;
        game.mUnknown40=211;
        GSMPlayerData player;
        player.mUnknown28=input.Slot();
        player.mUnknown10=input.Id();
        player.mUnknown2D=input.First();

        std::shared_ptr<GameSessionManager> manager;
        auto make=[&] {
            manager=GameSessionManager::Create();
            manager->SetTransport(transport);
            return manager.get();
        };
        auto& adapter=link->Adapter();
        adapter.hooks.createManager=[&]{ Created();return make(); };
        if (t.Phase()==2) {
            auto joiner=GameSessionManager::Create();
            joiner->SetTransport(transport);
            std::printf(" joined%u",joiner->BeginJoin(game,player));
            auto p=link->JoiningPlayer();
            Candidate(p.mUnknown10,p.mUnknown28,p.mUnknown2D,joiner->CopyGame()->mUnknown80,Bits(p.mUnknown0C));
        } else if (t.Phase()) {
            Check(link->Start(GSMGameData{},0));
            if (t.Phase()==4) Check(link->AnnounceLaunch());
            if (t.Existing()) Check(link->Attach(make()));
        }
        auto show=[&] {
            State(link->Phase(),link->HasSession(),adapter.CloseQueued(),!link->Connector().expired());
        };
        auto release=[&](GameSessionManager* actor) { Check(manager.get()==actor);manager.reset(); };
        show();
        if (t.EarlyRelease()) link->ReleaseLobbyHost(release);
        show();
        auto* value=link->CreateLobbyHost(game,player);
        std::printf(" result%u",value!=nullptr);
        if (value) {
            Check(manager.get()==value);
            auto p=manager->LocalPlayer();
            Candidate(p.mUnknown10,p.mUnknown28,p.mUnknown2D,manager->CopyGame()->mUnknown80,Bits(p.mUnknown0C));
        }
        show();
        link->ReleaseLobbyHost(release);
        show();
        manager.reset();
    }
};
} // namespace gsmlobbyhost

int main(int argc,char** argv) { return gsmhost::Run<gsmlobbyhost::Native>(argc,argv); }

#include "GameSessionManager.h"
#include "SteamPlayerStats.h"
#include "steamowner_native.h"
#include "steamcreate_fixture.h"
#include "gsmgame_native.h"

namespace steamcreate {
using namespace Moho;
inline SteamPlayerStats* stats=nullptr;
struct Native : Runtime {
    Case& c;
    GSMGameData game;
    std::shared_ptr<GameSessionManager> manager;
    SteamConnObject::LobbyState state;
    SteamConnObject::Services services;
    SteamConnObject conn;
    SteamConnObject::Services Services() {
        auto s=Runtime::Services();
        s.createLobby=[&](int type,U count) { return c.Create(type,count); };
        s.setLobbyData=Case::Metadata;
        s.hostResult=[](bool ok,U reason) { Check(ok || reason==0x80);Case::Result(ok); };
        s.startVoice=[](const GSMPlayerData& p) { Case::Voice(p.mUnknown10,p.mUnknown40.c_str()); };
        s.localPlayer=[&] { return manager->LocalPlayer(); };
        s.requestLeaderboards=Case::Boards;
        s.playerStats=[] { return stats; };
        s.match=[](GameSessionManager* p,U event,const SteamConnObject::MatchNotice& note) {
            Case::Notify(!!p,event,note.minimum,note.maximum,note.player.c_str(),
                         note.rating,note.otherPlayer.c_str(),note.otherRating);
        };
        s.createLobbyHost=[&](const GSMGameData&,const GSMPlayerData& p) {
            return c.Host(Id(p.mId),p.mUnknown40.c_str(),p.mUnknown0C,p.mUnknown10,p.mUnknown29,
                          p.mUnknown2A,p.mUnknown36,p.mUnknown38)?manager.get():nullptr;
        };
        return s;
    }
    explicit Native(Case& data):Runtime(data),c(data),services(Services()),conn(services) {
        gsmgame::Transfer(game,c.index,false);
        game.mUnknownD1=c.network();
        game.mUnknown1A0=c.mode();
        gsmgame::Player(game,0,c.slot(0));
        gsmgame::Player(game,1,c.slot(1));
        manager=GameSessionManager::Create(game,c.key(0));
        stats->SetInteger(0xb3,c.disconnects());
        stats->SetInteger(0xb4,c.completions());
    }
    void Start() {
        if (c.rankedRequest()) {
            state.kind=c.kind();
            state.progress=c.progress();
            state.rating=c.rating();
            state.ladder=c.ladder();
            state.faction=c.faction();
            state.flag200=c.flag();
            conn.Events().Callbacks().lobbyCreated=[this](Id id,U result) {
                state.Created(services,conn.Player(),game,id,result);
            };
            state.Create(services,conn.Callbacks(),game);
        } else {
            bool ok=conn.Begin(game);
            std::printf(" begun%u",U(ok));
            Check(!conn.Begin(game));
        }
    }
    void Result(Id lobby,U result,bool failed) {
        if (!conn.Callbacks().created.Pending()) {
            conn.Events().Callbacks().lobbyCreated(lobby,result);
            return;
        }
        U payload[4]={result,0,U(lobby),U(lobby>>32)};
        auto& cb=conn.Callbacks().created;
        cb.Run(payload,failed,cb.Pending());
        conn.Queue().Dispatch();
    }
    void Show() {
        auto status=c.rankedRequest()?state:conn.Snapshot();
        State(status.state,status.kind,status.progress,status.id,
              conn.Callbacks().created.Pending(),conn.Callbacks().data.Pending());
    }
};
} // namespace steamcreate
int main(int argc,char** argv) {
    Moho::SteamPlayerStats stats({});
    stats.OnReceived(0,1);
    steamcreate::stats=&stats;
    return steamcreate::Run<steamcreate::Native>(argc,argv);
}

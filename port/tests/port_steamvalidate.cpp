#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "GSMConnectionAdapter.h"
#include "steamowner_native.h"
#include "gsmgame_native.h"
#include "steamvalidate_fixture.h"

namespace steamvalidate {
using namespace Moho;

void CheckLifetime() {
    SteamConnObject::Services services;
    auto link=std::make_shared<GSMConnection>();
    services.BindConnection(link);
    auto manager=GameSessionManager::Create();
    std::weak_ptr<GameSessionManager> observer=manager;
    Check(link->Attach(manager.get()));
    int visits=0;
    services.withManager([&](GameSessionManager* current) {
        Check(current==manager.get() && link->Detach(current));
        manager.reset();
        Check(!observer.expired() && observer.lock().get()==current);
        services.withManager([&](GameSessionManager* second) { Check(!second);++visits; });
    });
    Check(observer.expired());
    GameSessionManager borrowed;
    Check(link->Attach(&borrowed));
    services.withManager([&](GameSessionManager* current) {
        Check(current==&borrowed && link->Detach(current));
        ++visits;
    });
    link.reset();
    services.withManager([&](GameSessionManager* current) { Check(!current);++visits; });
    Check(visits==3);
    SteamConnObject* owner=nullptr;
    services.readGame=[](GSMGameData& game) { game.mUnknown40=123;return true; };
    services.failJoin=[&] { owner->Close(); };
    SteamConnObject provider(services);
    owner=&provider;
    GSMPlayerData player;
    player.mUnknown10=123;
    Check(provider.JoinLobby(false,0,42,123));
    Check(!provider.AcceptConnection(20) && provider.Validate(player));
    Check(provider.Remove(player) && !provider.Snapshot().state);
}

struct Native : Runtime {
    Case& c;
    SteamConnObject conn;
    explicit Native(Case& data):Runtime(data),c(data),conn(Services()) {}
    void Exercise() {
        GSMGameData game;
        gsmgame::Player(game,0,c.slot(0));
        gsmgame::Player(game,1,c.slot(1));
        game.mUnknown40=c.key(0);
        auto manager=GameSessionManager::Create(game,c.key(0));
        auto link=std::make_shared<GSMConnection>();
        Check(link->Attach(manager.get()));
        auto services=Runtime::Services();
        services.BindConnection(link);
        if (!c.readable()) services.readGame=[](GSMGameData&) { return false; };
        services.failJoin=Case::Fail;
        if (c.listener()) services.match=[](GameSessionManager* session,U event,
                                           const SteamConnObject::MatchNotice& note) {
            Case::Notify(!!session,event,note.minimum,note.maximum,note.player.c_str(),note.rating,
                         note.otherPlayer.c_str(),note.otherRating);
        };
        SteamConnObject::LobbyState state;
        state.state=c.state();
        state.kind=c.kind();
        state.progress=c.progress();
        state.action=c.action();
        state.id=c.Key(31);
        state.rating=c.rating();
        state.range=c.range();
        GSMPlayerData remote;
        gsmplayer::Transfer(remote,c.slot(c.remote()),false);
        remote.mUnknown0C=c.remoteRating();
        bool accept=state.AcceptConnection(remote.mId);
        bool validate=state.Validate(remote);
        if (validate && state.kind==2) services.withManager([&](GameSessionManager* session) {
            state.Notify(services,conn.Player(),session,3);
        });
        bool remove=state.Remove(services,remote);
        Case::Result(accept,validate,remove,state.state,state.progress,state.action);
        link.reset();
    }
};
} // namespace steamvalidate
int main(int argc,char** argv) {
    steamvalidate::CheckLifetime();
    return steamvalidate::Run<steamvalidate::Native>(argc,argv);
}

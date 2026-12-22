#include "SteamConnObject.h"
#include "UserLuaConsole.h"
#include "ScrDiskWatcher.h"
#include "ThreadDispatch.h"
#include "gsmgame_native.h"
#include "steampublish_fixture.h"

namespace steampublish {
struct Native {
    static void Publish(const Data& data) {
        Moho::SteamConnObject::Services s;
        s.friends.localUser=[&] { return data.user(); };
        s.games.allowMultiplayer=[&] { return data.enabled(); };
        s.setLobbyData=Data::Put;
        Moho::SteamConnObject::LobbyState owner{data.state(),data.key(),data.rating(),
                                              data.range(),data.ladder()};
        GSMGameData game;
        gsmgame::Transfer(game,data.i,false);
        game.mUnknownD1=data.i%7!=3;
        game.mUnknown160=data.tags();
        game.mUnknown1A0=data.type();
        game.mUnknown1B7=(data.i/3)%2;
        owner.Publish(s,game);
    }
};
} // namespace steampublish
int main(int argc,char** argv) {
    using namespace Moho;
    MainThreadDispatcher().RegisterCurrentThread();
    CDiskWatchHost watch;
    UserLuaState state(&watch);
    UserLuaConsole::Scope active(state);
    auto& vm=state.VM();
    matchmeta::Verify(!vm.Run(matchmeta::setup,"@init") && !vm.Run("prepare(13)","@metadata"));
    return steampublish::Run<steampublish::Native>(argc,argv);
}

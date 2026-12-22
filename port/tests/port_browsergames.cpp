#include "GameBrowser.h"
#include "GameBrowserSearch.h"
#include "SteamConnObject.h"
#include <cstring>
#include <thread>
#include <type_traits>
#include "gsmgame_native.h"
#include "browsergames_fixture.h"

namespace browsergames {
static_assert(!std::is_copy_constructible_v<Moho::GameBrowserData> &&
              !std::is_move_constructible_v<Moho::GameBrowserData>);
static_assert(!std::is_copy_constructible_v<Moho::GameBrowser> &&
              !std::is_move_constructible_v<Moho::GameBrowser>);

// One native integration runs alongside the per-entry x86 comparisons.
// Both workers run against deterministic in-memory lobby services.
void TestBindings() {
    using namespace Moho;
    constexpr Id publicId=0x180000000000001ULL,friendId=0x180000000000002ULL;
    SteamConnObject::Services s;
    s.initialize=s.subscribed=[] { return true; };
    s.friends.localUser=[] { return Id(1); };
    s.friends.friendCount=[](unsigned) { return 1u; };
    s.friends.friendByIndex=[](unsigned,unsigned) { return Id(2); };
    s.friends.persona=[](Id) { return "Offline Friend"; };
    s.friends.gamePlayed=[](Id user,FriendFinder::Session& info) {
        info={12,user==2?friendId:0};
        return true;
    };
    s.games.data=s.friends.data=[](Id,const char* key) {
        return std::string(!std::strcmp(key,"name")?"Offline game":
                           !std::strcmp(key,"LobbyReady")?"1":"0");
    };
    s.games.at=[](unsigned) { return publicId; };
    s.games.request=[] { return Id(77); };
    s.games.worker.name=s.friends.worker.name=[](const char*) {};
    s.games.worker.sleep=s.friends.worker.sleep=[](unsigned) { std::this_thread::yield(); };
    SteamConnObject* current=nullptr;
    s.games.runCallbacks=[&] { current->Games().ListResult(77,1,false); };
    SteamConnObject provider(std::move(s));
    current=&provider;
    GameBrowserHost host;
    U previous=0;
    host.clearQuery=[&] { ++previous; };
    GameBrowserSearch binding(provider);
    binding.Bind(host);
    std::function<void(const GSMGameData&)> retired;
    U deliveries=0;
    {
        GameBrowser menu(host);
        menu.clock=[&] { return ++deliveries; };
        host.addQuery(" north, south ");
        Check(provider.Games().Terms()==std::vector<std::string>{"tag_north","tag_south"});
        host.clearQuery();
        Check(!previous && provider.Games().Terms().empty());
        host.beginFind(menu,2,1,false,false);
        host.beginFind(menu,1,1,false,false);
        provider.Games().Wait();
        provider.Friends().Wait();
        Check(menu.changed[0] && menu.changed[1] && deliveries==2);
        Check(menu.games[0].at(publicId).settings.mUnknown84=="Offline game");
        Check(menu.games[1].at(friendId).settings.mUnknown84=="Offline Friend");
        retired=menu.Receiver(false);
    }
    // Both a queued result and the finder's retained handler outlive the menu.
    retired(GSMGameData{});
    provider.Games().DataUpdate(publicId,publicId);
    Check(deliveries==2 && provider.Games().Listed()==2);
    host.stopFind();
    auto stale=host.clearQuery;
    GameBrowserSearch nested(provider);
    nested.Bind(host);
    binding.Unbind();
    host.clearQuery();
    Check(!previous);
    host.stopFind=[&] { previous+=10; };
    nested.Unbind();
    Check(!host.addQuery && !host.beginFind);
    host.stopFind();
    host.clearQuery();
    stale();
    Check(previous==12);
}

struct Native {
    Moho::GameBrowserData data;
    Native() {
        Check(!data.scene && !data.scrollbar && !data.passwordGroup && !data.passwordEdit &&
              data.password.empty() && data.search.empty() && !data.scroll && !data.maximum &&
              !data.mode && !data.tab && !data.filter && data.selected==-1 && !data.initialized &&
              !data.playersOnline && !data.unknown274 && !data.sort && !data.previousSort &&
              data.maps.empty() && !data.status && !data.reason);
        for (U i=0;i<4;++i) Check(data.ascending[i]==!i && !data.arrows[i]);
        for (auto& row:data.rows)
            Check(!row.id && !row.button && !row.lock && !row.name && !row.map &&
                  !row.players && !row.gameType && !row.ping && row.index==-1);
        data.clock=Now;
        data.filter=int(trial%5)-1;
    }
    ~Native() { if (trial&1) data.games[0]=Moho::GameBrowserData::Listings{}; }
    void Join(bool ok,U reason) { data.JoinResult(ok,reason); }
    void Receive(bool second,Id key,U seq) {
        GSMGameData game;
        gsmgame::Fill(game,seq);
        game.mUnknown38=key;
        if (seq&1) data.Receiver(second)(game);
        else Check(data.Receive(second,game));
        auto copy=data.games[second].at(key).settings;
        Check(copy.mUnknown38==key);
        copy.mUnknown38=gsmplayer::PlayerId(seq+56);
        gsmgame::Verify(copy,seq);
    }
    void Lookup(bool second,Id key) {
        auto& game=data.GetGame(second,key);
        Check(&game==&data.games[second].at(key));
    }
    void Erase(bool second,U first,U last) {
        auto& table=data.games[second];
        auto end=last==25?table.end():table.find(Key(last));
        auto it=table.erase(table.find(Key(first)),end);
        Check(it==end);
    }
    void Show(bool second) {
        const auto& list=data.games[second];
        State(U(list.size()),data.changed[second],data.FilterType(),data.status,data.reason);
        for (auto it=list.begin();it!=list.end();) {
            auto [id,entry]=*it++;
            auto& game=entry.settings;
            Value(id,entry.ticks,entry.id,game.mUnknown38,entry.locked,game.mUnknown17C,
                  U(game.mPlayers.size()),U(game.mOptions.size()),U(game.mUnknown84.size()));
        }
    }
};
} // namespace browsergames
int main(int argc,char** argv) {
    browsergames::TestBindings();
    return browsergames::Run<browsergames::Native>(argc,argv);
}
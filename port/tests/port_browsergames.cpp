#include "GameBrowserData.h"
#include "gsmgame_native.h"
#include "browsergames_fixture.h"

namespace browsergames {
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
        Check(data.Receive(second,game));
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
int main(int argc,char** argv) { return browsergames::Run<browsergames::Native>(argc,argv); }
#include "SCGameContainers.h"
#include "gsmplayer_native.h"
#include "scgamecontainers_fixture.h"
#include <iterator>

namespace scgamecontainers {
struct Native {
    Moho::gsm::StartPlayers players;
    explicit Native(Trial t) {
        for (U n=0;n<t.Size();++n) players.emplace(Byte(t.Key(n)),t.Player(n));
    }
    void List(Trial t) {
        Moho::gsm::MapPlayers items;
        for (U j=0;j<t.ListSize();++j) {
            GSMPlayerData player;
            gsmplayer::Transfer(player,t.Entry(j),false);
            gsmplayer::Runtime(player,false);
            items.push_back(player);
        }
        U j=0;
        for (auto& player:items) {
            gsmplayer::Transfer(player,t.Entry(j++),true);
            gsmplayer::Runtime(player,true);
            Player(player.mUnknown10,U(player.mUnknown40.size()));
        }
    }
    void Emit(Moho::gsm::StartPlayers::const_iterator it) const {
        if (it==players.end()) Empty();
        else Item(it->first,it->second);
    }
    void Lookup(Byte key) const {
        Emit(players.find(key));
        Emit(players.lower_bound(key));
    }
    void LookupIndex(U n) const { Lookup(std::next(players.begin(),n)->first); }
    void Dump() const {
        std::printf(" #%u",U(players.size()));
        for (auto& entry:players) Item(entry.first,entry.second);
    }
    void Erase(U first,U last,bool single) {
        auto it=std::next(players.begin(),first);
        auto stop=std::next(players.begin(),last);
        Emit(single?players.erase(it):players.erase(it,stop));
    }
};
} // namespace scgamecontainers
int main(int argc,char** argv) { return scgamecontainers::Run<scgamecontainers::Native>(argc,argv); }

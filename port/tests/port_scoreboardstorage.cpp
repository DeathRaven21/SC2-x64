#include "scoreboardstorage_fixture.h"
#include "Scoreboard.h"
#include "SimVectorInsert.h"
#include "UIMap.h"
#include <array>
#include <iterator>

namespace scoreboardstorage {
using namespace Moho;
struct Native {
    std::array<ui::ScoreboardPlayer,limit> players;
    std::map<int,ui::ScoreboardPlayer*> index;
    decltype(ui::Scoreboard::timers) timers;
    decltype(ui::Scoreboard::order) order;
    explicit Native(U) {
        for (U j=0;j<players.size();++j) players[j].player=int(j+1);
    }
    U Count() const { Check(index.size()==timers.size());return U(index.size()); }
    static U Token(const ui::ScoreboardPlayer* player) { return player?U(player->player):0; }
    void Set(int key,U j,float interval) {
        auto& player=ui::MapSlot<8>(index,key);
        auto& timer=ui::MapSlot<8>(timers,key);
        Entry(key,Token(player),Bits(timer));
        player=&players[j];
        timer=interval;
    }
    void Hint(U hint,int key,U j,float interval) {
        auto p=index.emplace_hint(std::next(index.begin(),hint),key,&players[j]);
        auto t=timers.emplace_hint(std::next(timers.begin(),hint),key,interval);
        Check(p->first==t->first);
        Entry(p->first,Token(p->second),Bits(t->second));
    }
    void InsertOrder(U j,U at,U from,bool null) {
        auto* player=null?nullptr:&players[j];
        auto p=SimVectorInsert<4>(order,at,from<j?order[from]:player);
        Check(p==order.begin()+at && order.size()==j+1);
        Size(U(order.size()),U(order.capacity()));
    }
    void Order() const { for (auto* p:order) Item(Token(p)); }
    void Dump() const {
        std::printf(" size%u",Count());
        for (auto& [key,p]:index) Entry(key,Token(p),Bits(timers.at(key)));
    }
    void Erase(U first,U last) {
        auto p=index.erase(std::next(index.begin(),first),std::next(index.begin(),last));
        auto t=timers.erase(std::next(timers.begin(),first),std::next(timers.begin(),last));
        Check((p==index.end())==(t==timers.end()));
        if (p==index.end()) std::printf(" end");
        else Entry(p->first,Token(p->second),Bits(t->second));
    }
    static void Limits() {
        ui::CheckMapSize<8>(0x1ffffffd);
        for (U j=0;j<2;++j) try {
            ui::CheckMapSize<8>(0x1ffffffe);
            Check(false);
        } catch (const std::length_error& e) { std::puts(e.what()); }
        Check(SimVectorCount<4>(0x3fffffff)==0x3fffffff);
        try {
            SimVectorAppendCapacity<4>(0x3fffffff);
            Check(false);
        } catch (const std::length_error& e) { std::puts(e.what()); }
    }
};
} // namespace scoreboardstorage
int main(int argc,char** argv) {
    return scoreboardstorage::Run<scoreboardstorage::Native>(argc,argv);
}

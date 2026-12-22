#include "steamowner_native.h"
#include "gsmgame_native.h"
#include "steamchoose_fixture.h"

namespace steamchoose {
using namespace Moho;
inline void Entry(const GSMGameData& g) {
    Case::Entry(Id(g.mId),U(g.mPlayers.size()),g.mUnknown84);
}
struct Native : Runtime {
    Case& c;
    SteamConnObject conn;
    explicit Native(Case& value):Runtime(value),c(value),conn(Services()) {}
    void Exercise() {
        SteamConnObject::LobbyState state;
        state.kind=c.ranked()?2:1;
        state.rating=c.rating();
        state.range=c.range();
        state.id=c.local();
        GSMGameData selected;
        std::list<GSMGameData> games;
        std::set<Id> rejected;
        for (U i=0;i<c.count();++i) {
            auto& g=games.emplace_back();
            g.mId=static_cast<long long>(c.lobby(i));
            if (i%2) gsmgame::Player(g,i,c.index*11+i);
            g.mUnknown84=c.name(i);
            c.values(i,g.mUnknown1A8,g.mUnknown1AC,g.mUnknown1B0);
            if (c.reject(i)) rejected.insert(Id(g.mId));
        }
        for (U k=0;k<3;++k) {
            state.progress=9;
            state.Select(games,rejected,selected);
            Case::Result(state.progress,U(games.size()));
            Entry(selected);
            for (const auto& g:games) Entry(g);
        }
        auto next=GameFinder::EraseListing(games,games.end());
        Check(next==games.begin());
        if (next!=games.end()) {
            auto expected=std::next(next);
            next=GameFinder::EraseListing(games,next);
            Check(next==expected && next==games.begin());
        }
        Case::Result(state.progress,U(games.size()));
    }
};
} // namespace steamchoose
int main(int argc,char** argv) {
    return steamchoose::Run<steamchoose::Native>(argc,argv);
}

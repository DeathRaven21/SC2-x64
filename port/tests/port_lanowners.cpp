#include "lanprovider_native.h"
#include "lanowners_fixture.h"

namespace lanowners {
using namespace lanprovider;
struct Owner {
    LanConnObject::Games games;
    explicit Owner(U) {}
    U Count() const { return U(games.size()); }
    void Emplace(Key key,U id,float when,const std::string& name) {
        LanConnObject::Entry entry;
        entry.updated=when;
        entry.game.mUnknown14=id;
        entry.game.mUnknown48=name;
        entry.game.mOptions.insert(name);
        LanConnObject::Games::value_type pair(key,entry);
        auto copy=pair;
        auto out=games.insert(copy);
        std::printf(" +%u.%x",unsigned(out.second),out.first->second.game.mUnknown14);
    }
    void Erase(U first,U last) {
        auto end=std::next(games.begin(),last);
        Check(games.erase(std::next(games.begin(),first),end)==end);
    }
    void Show() {
        std::printf(" size%u",Count());
        for (const auto& [key,entry]:games) {
            const auto& g=entry.game;
            Check(g.mOptions.size()==1 && *g.mOptions.begin()==g.mUnknown48);
            Item(key,g.mUnknown14,entry.updated,g.mUnknown48);
        }
    }
    void DropSocket(bool live) {
        Native host(Trial{0});
        std::unique_ptr<INetDatagramSocket> socket;
        if (live) socket=std::make_unique<Native::Socket>(host);
    }
};
} // namespace lanowners
int main(int argc,char** argv) {
    return lanowners::Run<lanowners::Owner>(argc,argv);
}

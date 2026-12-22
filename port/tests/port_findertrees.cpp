#include "GameFinder.h"
#include "findertrees_fixture.h"
#include <iterator>

namespace gsmtrees {
using Moho::GameFinder;
struct Native {
    GameFinder::Filters filters;
    GameFinder::KnownLobbies known;
    void Insert(const ListingKey& key,bool fresh) {
        GameFinder::Filter data{GameFinder::Filter::Kind(key.kind),key.text,
                                int(key.number),int(key.comparison)};
        Check(filters.emplace(key.name,data).second==fresh);
        Check(known.insert(key.lobby).second==fresh);
    }
    void Show(U size) {
        Check(filters.size()==size && known.size()==size);
        std::printf(" |%u",size);
        for (const auto& [name,data]:filters)
            ShowFilter(name.c_str(),data.text.c_str(),U(data.number),U(data.comparison),data.kind);
        for (Lobby id:known) ShowLobby(id);
    }
    void Erase(U first,U last,bool one) {
        auto erase=[&](auto& tree) {
            auto a=std::next(tree.begin(),first),b=std::next(tree.begin(),last);
            auto after=one?tree.erase(a):tree.erase(a,b);
            Check(after==b);
        };
        erase(filters);
        erase(known);
    }
    void Test(Trial t) { Exercise(*this,t); }
};
} // namespace gsmtrees
int main(int argc,char** argv) {
    return gsmtrees::Run<gsmtrees::Native>(argc,argv);
}

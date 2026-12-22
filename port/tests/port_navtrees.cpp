#include "navtrees_fixture.h"
#include "../src/moho/NavigationRouteState.h"

namespace navtrees {
using namespace Moho;
struct Native {
    // The obstacle map stores a pointer to the saved rectangle. This test
    // uses a numeric token for the value and compares the ordered keys.
    std::map<unsigned,U> saved;
    decltype(NavigationRouteState::mStarts) starts;
    bool obstacle;
    explicit Native(bool o):obstacle(o) {}
    void Insert(U key,U value) {
        if (obstacle) saved.emplace(key,value);
        else starts.emplace(key,NavigationRouteStart{
            {std::int16_t(value),std::int16_t(value>>16)},std::uint16_t(key)});
    }
    template<class Map> static void Locate(Map& map,U key,bool erase) {
        auto it=map.find(key);
        Out(it!=map.end());
        if (it==map.end()) return;
        Out(it->first);
        if (erase) {
            it=map.erase(it);
            Out(it==map.end()?0:it->first);
        }
    }
    void Find(U key,bool erase) {
        if (obstacle) Locate(saved,key,erase);
        else Locate(starts,key,erase);
    }
    template<class Map> static void Bounds(const Map& map) {
        Out(map.size());
        if (!map.empty()) { Out(map.begin()->first);Out(map.rbegin()->first); }
    }
    void Edges() { if (obstacle) Bounds(saved);else Bounds(starts); }
    void Clear() { saved.clear();starts.clear(); }
    void Finish(bool) { Clear();Out(saved.size()+starts.size()); }
};
} // namespace navtrees
int main(int argc,char** argv) { return navtrees::Run<navtrees::Native>(argc,argv); }

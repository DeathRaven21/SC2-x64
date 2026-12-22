#include "markertrees_fixture.h"
#include "../src/moho/AiMarker.h"
#include <iterator>
#include <utility>

namespace markertrees {
struct Native {
    Moho::AiMarkerUtility utility;
    Native() { utility.mMarkers.clear(); }
    U Count() const {
        Require(utility.mMarkers.size()==utility.mTrees.size());
        return U(utility.mMarkers.size());
    }
    void Put(int k,const std::string& key,const std::string& value,U j) {
        auto& g=utility.mTrees[key];
        if (g.mName.empty()) g.mName=value;
        utility.mMarkers[k].push_back({{float(j),2,-3},value});
    }
    void Copy(int k,const std::string& key,bool duplicate,U pos) {
        pos%=Count()+1;
        auto& trees=utility.mTrees;
        auto& lists=utility.mMarkers;
        auto pair=std::make_pair(duplicate?key:key+"_alt",trees.at(key));
        auto category=std::make_pair(duplicate?k:k+100,lists.at(k));
        trees.insert(std::next(trees.begin(),pos),pair);
        lists.insert(std::next(lists.begin(),pos),category);
    }
    void Snapshot(Digest& out) const {
        out.Word(Count());
        for (const auto& [key,graph]:utility.mTrees) {
            out.Name(key.c_str());out.Name(graph.mName.c_str());
        }
        for (const auto& [key,list]:utility.mMarkers) {
            out.Word(key);out.Word(U(list.size()));
            for (auto& m:list) out.Value(m.mName.c_str(),m.mPosition.x);
        }
    }
    template<class Map> static void EraseOne(Map& map,U pos) {
        auto it=std::next(map.begin(),pos);
        auto next=std::next(it);
        Require(map.erase(it)==next);
    }
    void Erase(U pos) {
        EraseOne(utility.mTrees,pos);
        EraseOne(utility.mMarkers,pos);
    }
};
} // namespace markertrees
int main(int argc,char** argv) { return markertrees::Run<markertrees::Native>(argc,argv); }

#include "../src/moho/UICommandGraph.h"
#include "graphtable_fixture.h"

namespace tabletest {
using namespace Moho;
template<class T> U Address(T* p) { return U(reinterpret_cast<std::uintptr_t>(p)); }
struct Native {
    GraphTable<UserCommand*,CommandWaypoint> nodes;
    GraphTable<std::pair<CommandWaypoint*,CommandWaypoint*>,CommandEdge> edges;
    GraphTable<int,float> widths;
    Trace result;
    void Visit(Key key,U value) {
        auto* token=reinterpret_cast<UserCommand*>(std::uintptr_t(key.a));
        auto range=nodes.equal_range(token);
        bool seen=range.first!=nodes.end();
        Check(range.second==(seen?std::next(range.first):nodes.end()));
        auto& node=nodes[token];
        if (!seen) node.id=value;
        else Check(&range.first->second==&node);
        result.Add(node.id);

        auto* a=reinterpret_cast<CommandWaypoint*>(std::uintptr_t(key.a));
        auto* b=reinterpret_cast<CommandWaypoint*>(std::uintptr_t(key.b));
        auto& link=edges[{a,b}];
        if (!link.count) link.count=value;
        result.Add(link.count);
        auto [it,ok]=widths.try_emplace(int(key.a),float(value));
        Check(ok==!seen && widths.find(int(key.a))==it);
        result.Add(floats::Bits(it->second));
    }
    void ResetEdges() { edges.clear(); }
    void Dump() {
        result.Add(U(nodes.size()));result.Add(U(nodes.BucketCount()));
        for (const auto& [k,node]:nodes) result.Entry(Address(k),0,node.id);
        result.Add(U(edges.size()));result.Add(U(edges.BucketCount()));
        for (const auto& [k,edge]:edges) result.Entry(Address(k.first),Address(k.second),edge.count);
        result.Add(U(widths.size()));result.Add(U(widths.BucketCount()));
        for (const auto& [k,width]:widths) result.Entry(unsigned(k),0,floats::Bits(width));
        result.Print();
    }
};
void HighKeys() {
    GraphTable<UserCommand*,CommandWaypoint> nodes;
    auto* a=reinterpret_cast<UserCommand*>(0x100000020ull);
    auto* b=reinterpret_cast<UserCommand*>(0x200000020ull);
    nodes[a].id=7;nodes[b].id=8;
    auto* first=&nodes[a];
    for (unsigned i=0;i<500;++i) nodes[reinterpret_cast<UserCommand*>(std::uintptr_t(i))].id=i;
    Check(first==&nodes[a] && nodes[a].id==7 && nodes[b].id==8 && nodes.size()==502);
}
} // namespace tabletest
int main(int argc,char** argv) {
    tabletest::HighKeys();
    return tabletest::Run<tabletest::Native>(argc,argv);
}

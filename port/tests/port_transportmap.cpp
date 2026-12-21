#include "transportmap_fixture.h"
#include "../src/moho/Unit.h"
#include "../src/moho/AiTransportImpl.h"
#include <iterator>
#include <map>

namespace transportmap {
using Groups=std::map<std::string,Moho::CAiTransportImpl::Bones>;
struct Native {
    Groups tree;
    static void Setup() {}
    void Add(const std::string& name,const Item* items,U size) {
        Groups::mapped_type points;
        for (U i=0;i<size;++i) {
            auto& p=items[i];
            points.push_back({p.index,{p.x,p.y,p.z},p.value});
        }
        auto [it,ok]=tree.emplace(name,points);
        Print(U(ok));
        Check(it->first==name);
    }
    void Dump() const {
        Print(U(tree.size()));
        for (auto& [name,points]:tree) {
            Name(name);
            Print(U(points.size()));
            for (auto& p:points) Print(p);
        }
        for (auto i=tree.rbegin();i!=tree.rend();++i) Name(i->first);
    }
    void Output(Groups::const_iterator it) const {
        if (it==tree.end()) std::printf("- ");
        else Name(it->first);
    }
    void Find(const std::string& key) const { Output(tree.lower_bound(key)); }
    void Erase(U i) { Output(tree.erase(std::next(tree.begin(),i))); }
    void Erase(U i,U j) {
        Output(tree.erase(std::next(tree.begin(),i),std::next(tree.begin(),j)));
    }
};
} // namespace transportmap
int main(int argc,char** argv) { return transportmap::Run<transportmap::Native>(argc,argv); }

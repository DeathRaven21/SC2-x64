#include "techvector_fixture.h"
#include "../src/moho/ResearchFrameVector.h"
#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace techvector {
using namespace Moho;
struct Native {
    std::vector<STIResearchDefinitions> v;
    std::vector<ResearchChanges> changes;
    STIResearchDefinitions source;
    U Size() const { return U(v.size()); }
    U Capacity() const { return U(v.capacity()); }
    explicit Native(U seed) {
        for (U i=0;i<seed%7;++i)
            Check(source.emplace(seed*0xaba73u+((i*7)%11),STIResearchInfo{Name(seed,i),~i}).second);
        STIResearchDefinitions copies[]{source,source};
        for (auto& map:copies) {
            Check(map.size()==source.size());
            if (!map.empty()) map.erase(map.begin());
        }
        std::fill(copies,copies+2,source);
        if (!source.empty()) copies[0].erase(copies[0].begin());
        Check(std::copy(copies,copies+1,copies+1)==copies+2);
        if (seed) for (auto& map:copies) {
            Show(U(map.size()));
            for (auto& [key,info]:map) DumpItem(key,info.mName.c_str(),info.mFlags);
        }
    }
    std::uintptr_t First(U i) const {
        return v[i].empty()?0:reinterpret_cast<std::uintptr_t>(&*v[i].begin());
    }
    void Resize(U n) {
        if (n%2) ResizeResearchDefinitions(v,n,source);
        else ResizeResearchDefinitions(v,n);
        ResizeResearchChanges(changes,n);
        Check(Size()==n && changes.size()==n);
        for (auto& item:changes) Check(item.empty());
        Show(U(changes.capacity()));
    }
    void Erase(U first,U last) {
        U old=Size();
        EraseResearchDefinitions(v,first,last);
        Check(Size()==old-(last-first));
    }
    void Insert(U index,U count,U src) {
        InsertResearchDefinitions(v,index,count,src==~0u?source:v[src]);
    }
    void Remove(U i,U seed) {
        auto& map=v[i];
        if (map.empty()) return;
        auto it=std::next(map.begin(),seed%map.size());
        Show(it->first);
        auto next=map.erase(it);
        Show(next==map.end()?~0u:next->first);
    }
    void Dump(U i) const {
        Show(U(v[i].size()));
        for (auto& [key,info]:v[i]) DumpItem(key,info.mName.c_str(),info.mFlags);
    }
};
} // namespace techvector

int main(int argc,char** argv) {
    techvector::Native d(0);
    try {
        d.Insert(0,0x15555556,~0u);
        std::abort();
    } catch (const std::length_error& e) {
        techvector::Check(std::string(e.what())=="vector<T> too long" && d.v.empty());
    }
    return researchvec::Run<techvector::Native>(argc,argv);
}

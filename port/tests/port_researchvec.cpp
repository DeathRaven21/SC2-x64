#include "researchvec_fixture.h"
#include "../src/moho/ResearchFrameVector.h"
#include <iterator>
#include <stdexcept>
#include <string>

namespace researchvec {
using namespace Moho;
struct Native {
    std::vector<ResearchChanges> v;
    ResearchChanges source;
    U Size() const { return U(v.size()); }
    U Capacity() const { return U(v.capacity()); }
    explicit Native(U seed) {
        for (U i=0;i<seed%10;++i)
            Check(source.emplace(seed*0xaba73u+((i*7)%11),SResearchSyncInfo{seed^i,~i}).second);
        ResearchChanges copy;
        copy=source;
        Check(copy.size()==source.size());
        if (!copy.empty()) Check(&*copy.begin()!=&*source.begin());
        ResearchChanges copies[]{source,source};
        for (auto& map:copies) {
            Check(map.size()==source.size());
            if (!map.empty()) map.erase(map.begin());
        }
        copies[1]=source;
        if (seed) for (auto& map:copies) {
            Show(U(map.size()));
            for (auto& [key,info]:map) { Show(key);Show(info.mWord0);Show(info.mWord4); }
        }
    }
    std::uintptr_t First(U i) const {
        return v[i].empty()?0:reinterpret_cast<std::uintptr_t>(&*v[i].begin());
    }
    void Resize(U n) {
        ResizeResearchChanges(v,n,source);
        Check(Size()==n);
    }
    void Erase(U first,U last) {
        U old=Size();
        EraseResearchChanges(v,first,last);
        Check(Size()==old-(last-first));
    }
    void Insert(U index,U count,U src) {
        InsertResearchChanges(v,index,count,src==~0u?source:v[src]);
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
        for (auto& [key,info]:v[i]) { Show(key);Show(info.mWord0);Show(info.mWord4); }
    }
};
} // namespace researchvec

int main(int argc,char** argv) {
    researchvec::Native d(0);
    try {
        d.Insert(0,0x15555556,~0u);
        std::abort();
    } catch (const std::length_error& e) {
        researchvec::Check(std::string(e.what())=="vector<T> too long" && d.v.empty());
    }
    return researchvec::Run<researchvec::Native>(argc,argv);
}

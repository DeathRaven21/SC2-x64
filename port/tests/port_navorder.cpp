#include "navorder_fixture.h"
#include "../src/moho/NavigationOrder.h"

namespace navorder {
using namespace Moho;
struct Agent final : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    Agent agents[capacity];
    NavigationGroupSlot slots[capacity];
    explicit Native(const Trial& d) {
        for (U i=0;i<d.n;++i) {
            auto& e=d.data[i];
            agents[i].mAgentId=slots[i].mSlotId=i;slots[i].mSize=e.size;
            agents[i].mPosition={floats::FromBits(e.x),0,floats::FromBits(e.z)};
            slots[i].mGoal={floats::FromBits(e.gx),floats::FromBits(e.gz)};
        }
    }
    static U Index(NavigationAgent* a) { return a->mAgentId; }
    static U Index(NavigationGroupSlot* s) { return s->mSlotId; }
    template<class T> static void Dump(const std::vector<T*>& v) {
        Out(v.size());Out(v.capacity());
        for (auto* p:v) Id(Index(p));
        std::putchar('|');
    }
    void Grow(const Trial& d) {
        std::vector<U> counts(d.n,d.fill);
        Out(counts.size());
        for (auto x:counts) if (x!=d.fill) std::abort();
        std::vector<NavigationAgent*> v(d.initial);
        U seed=d.seed;
        for (U i=0;i<d.initial;++i) v[i]=agents+i;
        while (v.size()<d.n) {
            U old=v.size(),add=std::min(1+seed%9,d.n-old);
            seed=seed*1664525u+1013904223u;
            detail::ExtendAgents(v,add);
            for (U i=old;i<v.size();++i) v[i]=agents+i;
            Out(v.capacity());
        }
        Dump(v);
        v.reserve(d.n+capacity);
        Dump(v);
    }
    template<class T,class Compare> void Heap(T* objects,U n,Compare cmp) {
        std::vector<T*> v(n);
        for (U j=0;j<n;++j) v[j]=objects+j;
        detail::GameSorter<decltype(v.begin()),Compare> sorter{cmp};
        auto first=v.begin(),last=v.end();
        for (int j=int(n/2);j-->0;) sorter.Sift(first,j,int(n),first[j]);
        Dump(v);
        while (last-first>1) sorter.PopHeap(first,last--);
        Dump(v);
    }
    void Sort(const Trial& d) {
        Heap(slots,d.n,detail::LargerSlot{});
        Heap(agents,d.n,detail::ByAgentPosition{false});
        Heap(agents,d.n,detail::ByAgentPosition{true});
        Heap(slots,d.n,detail::BySlotGoal{false});
        Heap(slots,d.n,detail::BySlotGoal{true});
    }
};
} // namespace navorder
int main(int argc,char** argv) { return navorder::Run<navorder::Native>(argc,argv); }

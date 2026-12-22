#include "../src/moho/ScopedWeakPtr.h"
#include "weakqueues_fixture.h"
#include <string>
#include <type_traits>

namespace Moho { class Unit; class CPlatoon; }
namespace weakqueues {
using namespace Moho;
template<bool Platoon> struct Native {
    using T=std::conditional_t<Platoon,CPlatoon,Unit>;
    using Link=ScopedWeakPtr<T>;
    WeakLink* heads[4]{};
    std::vector<Link> v[5];
    void Resize(U k,U n) {
        if (n>v[k].size()) InsertWeak(v[k],v[k].size(),n-v[k].size(),Link{});
        else v[k].resize(n);
    }
    void Set(U k,U at,U target) { v[k][at].WeakLink::Set(target?heads+target-1:nullptr); }
    void Reserve(U k,U n) { v[k].reserve(n); }
    void Insert(U k,U at,U count,U source) {
        auto it=InsertWeak(v[k],at,count,v[k][source]);
        Check(it==v[k].begin()+at);
    }
    void Erase(U k,U first,U last) {
        auto it=v[k].erase(v[k].begin()+first,v[k].begin()+last);
        Check(it==v[k].begin()+first);
    }
    void Copy(U dst,U src) { std::vector<Link>(v[src]).swap(v[dst]); }
    void Assign(U dst,U src) { v[dst]=v[src]; }
    U Label(WeakLink* p) const {
        for (U k=0;k<5;++k)
            for (U i=0;i<v[k].size();++i)
                if (p==&v[k][i]) return 1+i+64*k;
        std::abort();
    }
    void Trace() const {
        for (auto& list:v) {
            Show(U(list.size()));Show(U(list.capacity()));
            for (auto& item:list) Show(item.mOwner?U(item.mOwner-heads)+1:0);
        }
        for (auto* p:heads) {
            U n=0;
            for (;p;p=p->mNext) {
                Check(++n<128);
                Show(Label(p));
            }
            Show(0);
        }
    }
    void Clear() {
        for (auto& list:v) std::vector<Link>().swap(list);
        for (auto* p:heads) Check(!p);
    }
    static void Limits() {
        std::vector<Link> items;
        try { InsertWeak(items,0,0x20000000,Link{}); }
        catch (const std::length_error& e) {
            Check(std::string(e.what())=="vector<T> too long" && items.empty());
            return;
        }
        std::abort();
    }
};
} // namespace weakqueues

int main(int argc,char** argv) { return weakqueues::Cases<weakqueues::Native>(argc,argv); }

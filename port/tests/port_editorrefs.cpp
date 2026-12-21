#include "editorrefs_fixture.h"
#include "../src/moho/SimConsoleCommands.h"

namespace editorrefs {
using namespace Moho;
struct Native {
    U items[11]{};
    std::vector<U*> slots;
    WeakLink* heads[4][2]{};
    WeakLink links[7]{};
    static void Setup() {}
    static void Finish() {}
    void Reserve(U n) { slots.reserve(n); }
    void Insert(U at,U source,U id) {
        U* value=items+id;
        auto& src=source==~0u?value:slots[source];
        auto it=slots.insert(slots.begin()+at,src);
        Check(it==slots.begin()+at);
    }
    void Show() {
        for (auto* p:slots) std::printf("%x",U(p-items));
        U* copy[11]{};
        Check(std::fill_n(copy,11,slots[0])==copy+11);
        for (auto* p:copy) Check(p==slots[0]);
        std::vector<U*>{}.swap(slots);
        Check(slots.empty() && !slots.capacity());
    }
    void Link(U kind,U i,U owner) { links[i].Set(owner<4?&heads[owner][kind]:nullptr); }
    void Drop(U,U i) { links[i].UnlinkFromChain();links[i]={}; }
    void Chains(U kind) const {
        U count=0;
        for (auto& row:heads) {
            std::putchar('/');
            for (auto* p=row[kind];p;p=p->mNext) {
                U i=U(p-links);
                Check(i<7 && p->mOwner==&row[kind] && ++count<=7);
                std::printf("%u",i);
            }
        }
    }
    void Selection(U size,U shape) {
        UserEntity owners[4];
        SimConsoleContext view;
        for (U i=0;i<size;++i) {
            U j=shape==0?i:shape==1?size-1-i:(i+size/2)%size;
            view.selected.try_emplace(j,j%3?owners+j%4:nullptr);
        }
        for (auto it:{view.selected.begin(),std::prev(view.selected.end())}) {
            auto* entity=it->second.Get();
            std::printf(" %u.%u",it->first,entity?U(entity-owners)+1:0);
        }
    }
};
} // namespace editorrefs
int main(int argc,char** argv) { return editorrefs::Run<editorrefs::Native>(argc,argv); }

#include "../src/moho/SelectionPass.h"
#include "selectionstore_fixture.h"

namespace store {
using namespace Moho;
struct Host {
    UserEntity raw[n];
    draw::SelectionPass pass;
    UserEntity* Ptr(U i) { return i==n ? nullptr : raw+i; }
    Host() {
        for (U i=0;i<n;++i) raw[i].mId={(n-i)%3};
    }
    void Add(U i) { pass.AddAdditional(Ptr(i)); }
    void Clear(bool global) {
        if (global) pass.ClearAdditional();
        else pass.additional.clear();
        for (auto& item:raw) Check(!item.mWeakHead);
    }
    void Expire(U i) { WEAK_InvalidateAll(raw[i].mWeakHead); }
    void Dump(U expired=~0u) {
        const auto& set=pass.additional;
        Put(set.size());
        for (U i=0;i<=n;++i) {
            auto* p=Ptr(i);
            auto match=set.find(p),lower=set.lower_bound(p);
            auto* previous=p?p->mWeakHead:nullptr;
            Check(set.count(p)==std::size_t(match!=set.end()));
            using Entry=UserSelection::value_type;
            {
                auto a=std::make_unique<Entry>(p,p);
                Entry b(p,p);
                Check(a->first==p && b.first==p && a->second.Get()==p && b.second.Get()==p);
                Check(a->second.mNext==previous && b.second.mNext==(p?&a->second:nullptr));
                a.reset();
                Check(b.second.mNext==previous && (!p || p->mWeakHead==&b.second));
            }
            if (p) Check(p->mWeakHead==previous);
            Put(match!=set.end());
            Put(lower==set.end() ? ~0u : lower->first ? U(lower->first-raw) : n);
            if (match!=set.end()) {
                Put(match->second.Get()!=nullptr);
                Check(match->second.Get()==(i==expired ? nullptr : p));
                if (i==expired) Check(!p->mWeakHead);
                else if (p) Check(p->mWeakHead==&match->second && !match->second.mNext);
            } else if (p) Check(!p->mWeakHead);
        }
    }
    void Flashes(U count,U moves) {
        auto& list=pass.flashes;
        auto dump=[&] {
            Put(list.empty());
            for (auto& flash:list) Put(flash.entity.Get()-raw);
            Put(~0u);
        };
        decltype(list.begin()) links[7];
        dump();
        for (U j=0;j<count;++j) {
            links[j]=list.emplace(list.end());
            links[j]->entity.Set(raw+j);
        }
        for (U j=0;j<count;++j) if (moves&(1u<<j)) list.splice(list.end(),list,links[j]);
        dump();
        for (U j=0;j<count;++j) if (moves&(0x100u<<j)) list.erase(links[j]);
        dump();
        list.clear();
        dump();
    }
};
} // namespace store

int main(int argc,char** argv) { return store::Run<store::Host>(argc,argv); }

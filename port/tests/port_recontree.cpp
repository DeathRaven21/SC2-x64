#include "recontree_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/UnitLifecycle.h"
#include <algorithm>
#include <iterator>

namespace recontree {
using namespace Moho;
struct Native {
    Entity sources[2];
    ReconBlip contacts[3];
    ReconBlipMap map;
    EntityDB db;
    std::vector<EntId> ids;
    Entity* Source(U k) { return k?&sources[k-1]:nullptr; }
    ReconBlip* Contact(U k) { return k?&contacts[k-1]:nullptr; }
    void Add(U id,U source,U contact) {
        SReconKey key(id);
        key.mSource.Set(Source(source));
        map.emplace(key,Contact(contact));
    }
    void Reverse(const Sample& d) {
        auto it=map.end();
        auto order=d.Order();
        for (auto j=order.rbegin();j!=order.rend();++j) {
            --it;
            Check(it->first.mSource.Get()==Source(d.Owner(*j)) && it->second==Contact(d.Contact(*j)));
            Out(it->first.mId.value);
            Out(d.Contact(*j));
        }
        Check(it==map.begin());
    }
    void Links() {
        for (auto& src:sources) {
            U count=0;
            for (auto* w=src.mWeakHead;w;w=w->mNext) {
                auto it=std::find_if(map.begin(),map.end(),[&](const auto& p){return &p.first.mSource==w;});
                Check(it!=map.end() && ++count<=map.size());
                Out(it->first.mId.value);
            }
            Out(count);
        }
    }
    void Unlink(U k) {
        auto it=std::next(map.begin(),k);
        map.erase(it);
    }
    void Contacts(const Sample& d) {
        auto n=d.Count();
        ReconBlip* values[16];
        for (U j=0;j<n;++j) values[j]=Contact(d.Contact(j));
        decltype(UnitLifecycle::mReconBlips) raw;
        raw.InsertRange(raw.end(),values,values+n);
        std::vector<ReconBlip*> copied(n);
        Check(std::copy(raw.begin(),raw.end(),copied.begin())==copied.end());
        for (auto* p:copied) Out(p?U(p-contacts)+1:0);
    }
    void Reserve(U prefix) {
        ids.push_back(db.Allocate(prefix));
        Out(db.Entries().begin()->first);
    }
    void ClearIds() {
        for (auto id:ids) db.Release(id);
        Check(db.Entries().begin()==db.Entries().end());
    }
};
} // namespace recontree
int main(int argc,char** argv) { return recontree::Run<recontree::Native>(argc,argv); }

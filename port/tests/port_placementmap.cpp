#include "../src/moho/PlacementQueue.h"
#include "placementmap_fixture.h"
#include <iterator>

namespace placementmap {
struct Owner { U id; ~Owner() { Release(id); } };
struct Native {
    using Queue=Moho::draw::PlacementQueue<Owner>;
    std::shared_ptr<Owner> values[20]{};
    Queue q,other;
    Native() { for (U j=1;j<20;++j) values[j].reset(new Owner{j}); }
    U Size() const { return U(q.entries.size()); }
    bool Insert(U key,U index) {
        auto [it,inserted]=q.Insert(key,values[index]);
        Check(it->first==key);
        return inserted;
    }
    U Find(U key) {
        auto it=q.Find(key);
        return it==q.entries.end()?~0u:it->second?it->second->id:0;
    }
    void Copy() { Queue clone(q);other.Swap(clone); }
    void Swap(bool self) { q.Swap(self?q:other); }
    void Assign(bool self) { q=self?q:other; }
    void Erase(U first,U last) {
        auto end=std::next(q.entries.begin(),last);
        auto it=q.Erase(std::next(q.entries.begin(),first),end);
        Check(it==std::next(q.entries.begin(),first));
    }
    void Trace() const {
        std::printf(" %x:",Size());
        for (auto& [key,h]:q.entries) std::printf("%x.%x.%x,",key,h?h->id:0,U(h.use_count()));
    }
    void DropReferences() { for (auto& h:values) h.reset(); }
    void Finish() { q.Clear();other.Clear(); }
    static void Limits() {
        Queue::CheckSize(0x15555553u);
        try { Queue::CheckSize(0x15555554u);std::abort(); }
        catch (const std::length_error& e) { std::puts(e.what()); }
    }
};
} // namespace placementmap
int main(int argc,char** argv) { return placementmap::Cases<placementmap::Native>(argc,argv); }

#include "../src/moho/PlacementQueue.h"
#include "../src/moho/SimVectorCount.h"
#include "uihandleowners_fixture.h"
#include <iterator>
#include <vector>

namespace uihandleowners {
// Neither original global has any live insertion path. Exercise the native
// shared-handle destructors without adding a dormant cache to the renderer.
struct Owner { U id; ~Owner() { Release(id); } };
struct Native {
    using Handle=std::shared_ptr<Owner>;
    using Pairs=std::vector<std::pair<Handle,Handle>>;
    Moho::draw::PlacementQueue<Owner> q;
    Handle values[20]{};
    Pairs pairs;
    Native() { for (U j=1;j<20;++j) values[j].reset(new Owner{j}); }
    void Reserve(U n) { pairs.reserve(Moho::SimVectorCount<16>(n)); }
    void Append(U a,U b) { pairs.emplace_back(values[a],values[b]); }
    U Size() const { return U(q.entries.size()); }
    bool Insert(U key,U index) {
        auto [it,inserted]=q.Insert(key,values[index]);
        Check(it->first==key);
        return inserted;
    }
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
    void DropPairs() {
        for (auto& pair:pairs) {
            pair.second.reset();
            pair.first.reset();
        }
        Pairs{}.swap(pairs);
    }
    void Finish() { q.Clear();DropPairs(); }
    static void Limits() {
        Moho::SimVectorCount<16>(0xfffffffu);
        try { Moho::SimVectorCount<16>(0x10000000u);std::abort(); }
        catch (const std::length_error& e) { std::puts(e.what()); }
    }
};
} // namespace uihandleowners
int main(int argc,char** argv) { return uihandleowners::Cases<uihandleowners::Native>(argc,argv); }

#include "../src/moho/STIUnitIds.h"
#include "../src/moho/WeakObject.h"
#include "stiunitids_fixture.h"

namespace unitids {
using namespace Moho;
struct Target final : WeakObject {
    EntId id{};
    static Target* FromWeakHead(WeakLink** head) {
        return head ? static_cast<Target*>(reinterpret_cast<WeakObject*>(head)) : nullptr;
    }
};

struct List {
    STIUnitIds ids;
    explicit List(U) {}
    List(const List& other):ids(other.ids) { Check(ids.begin()!=other.ids.begin()); }
    U Size() const { return U(ids.size()); }
    U Capacity() const { return U(ids.capacity()); }
    void Reset(U) { ids.ResetStorage(); }
    void Reserve(U n) { ids.reserve(n); }
    void Push(U id) { AppendUnitId(ids,{id}); }
    void Clear() { ids.EraseRange(ids.begin(),ids.end()); }
    void Insert(U at,const U* first,U n) {
        EntId values[27]{};
        for (U j=0;j<n;++j) values[j]={first[j]};
        ids.InsertRange(ids.begin()+at,values,values+n);
    }
    void Erase(U at,U count) { ids.EraseRange(ids.begin()+at,ids.begin()+at+count); }
    void Assign(List& other) { ids=other.ids; }
    void Append(const Source& src) {
        std::array<WeakPtr<Target>,44> links{};
        Target targets[8];
        for (U j=0;j<8;++j) targets[j].id={src.id[j]};
        {
            Target removed;
            for (U j=0;j<links.size();++j) {
                int k=src.picks[j];
                links[j].Set(k>=0 ? &targets[k] : k==-1 ? nullptr : &removed);
            }
        }
        AppendUnitIds(ids,links,[](const Target& t) { return t.id; });
    }
    void Trace() {
        Begin(Size(),Capacity());
        for (auto id:ids) Value(id.value);
    }
};
} // namespace unitids

int main(int argc,char** argv) {
    unitids::RunCase<unitids::List>(argc>1 ? std::atoi(argv[1]) : 512);
}

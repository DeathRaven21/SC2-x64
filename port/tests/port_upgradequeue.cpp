#include "upgradequeue_fixture.h"
#include "../src/moho/EntityFrameVector.h"
#include "../src/moho/Sim.h"
#include <cstring>

namespace upgradequeue {
using namespace Moho;
using Pair=std::pair<EntId,EntId>;
static_assert(FrameSlotWidth(static_cast<const Pair*>(nullptr))==8);
struct Native {
    Sim sim;
    std::vector<Pair>& v=sim.mUnitUpgrades;
    explicit Native(U reserve) { v.reserve(reserve); }
    U Capacity() { return U(v.capacity()); }
    void Clear() { v.clear(); }
    void Push(bool append,U n,U at,U source,U from,U to) {
        Pair one{{from},{to}};
        const Pair& value=source<n ? v[source]:one;
        if (append) sim.QueueUnitUpgrade(value.first,value.second);
        else {
            auto it=InsertFrameRecords(v,at,1,value);
            Check(it==v.begin()+at);
        }
        Check(v.size()==n+1);
    }
    void Show(U n) {
        Check(v.size()==n);
        for (auto& value:v) Emit(value.first.value,value.second.value);
        std::putchar('|');
    }
    static void Finish() {
        std::vector<Pair> v{{{9},{10}}};
        try { InsertFrameRecords(v,0,0x1fffffffu,v.front()); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long") && v.size()==1);
            Check(v[0].first.value==9 && v[0].second.value==10);
            return;
        }
        std::abort();
    }
};
} // namespace upgradequeue
int main(int argc,char** argv) { return upgradequeue::Run<upgradequeue::Native>(argc,argv); }

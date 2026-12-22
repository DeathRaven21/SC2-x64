#include "rangevector_fixture.h"
#include "../src/moho/RangeRings.h"

namespace rangevector {
struct Native {
    Moho::RangeRings list;
    U Capacity() const { return list.values.capacity(); }
    void Push(const Ring& r) { list.Add({r.x,r.z,r.minimum,r.maximum}); }
    void Insert(U pos,U source) { list.Insert(pos,list.values[source]); }
    void PrintAll() const {
        Print(U(list.values.size()));
        Print(Capacity());
        for (const auto& ring:list.values) Print(ring);
    }
    void Clear() { list.Clear(); }
    void NoRush(U state,const Ring& pair,int ticks,float radius) {
        Moho::IArmy army;
        army.mVariable.mPoint164={pair.x,pair.z};
        army.mVariable.mPoint174={pair.minimum,pair.maximum};
        army.mVariable.mUnknown16C=ticks;
        army.mVariable.mUnknown170=radius;
        list.NoRush(state>1?&army:nullptr);
    }
    static void CheckLimits() {
        Check(Moho::SimVectorAppendCapacity<16>(0xffffffe)==0xfffffff);
        try { Moho::SimVectorAppendCapacity<16>(0xfffffff);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace rangevector
int main(int argc,char** argv) { return rangevector::Run<rangevector::Native>(argc,argv); }
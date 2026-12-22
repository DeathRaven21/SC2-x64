#include "navslotvec_fixture.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/NavigationSlotVector.h"
#include <string>

namespace navslotvec {
using namespace Moho;
using Slot=NavigationGroupSlot;
struct Agent final : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    Agent owners[limit+1];
    Slot Decode(const Row& v) {
        Slot s;
        s.mAgent=owners+v.owner-1;s.mAgent->mAgentId=v.owner;
        s.mSlotId=v.id;s.mSize=v.descriptor;s.mUnknown09=v.descriptor>>8;
        s.mUnknown34=v.flags;s.mFlags35=v.flags>>8;
        auto vec=[&](U j) { return SCoordsVec2{floats::FromBits(v.f[j]),floats::FromBits(v.f[j+1])}; };
        s.mOffset=vec(0);s.mUnknown14=vec(2);s.mPrevious=vec(4);s.mGoal=vec(6);
        s.mUnknown2C=floats::FromBits(v.f[8]);s.mDistanceSquared=floats::FromBits(v.f[9]);
        return s;
    }
    static void Dump(const Slot& s,bool high) {
        Row r{};
        r.owner=s.mAgent->mAgentId;r.id=s.mSlotId;r.descriptor=s.mSize|(s.mUnknown09<<8);
        r.flags=s.mUnknown34|(s.mFlags35<<8);
        U i=0;
        for (auto v:{s.mOffset,s.mUnknown14,s.mPrevious,s.mGoal}) {
            r.f[i++]=floats::Bits(v.x);r.f[i++]=floats::Bits(v.z);
        }
        r.f[8]=floats::Bits(s.mUnknown2C);r.f[9]=floats::Bits(s.mDistanceSquared);
        Show(r,high);
    }
    void Copy(const Trial& d) {
        std::vector<Slot> slots;
        detail::InsertNavigationSlot(slots,0,{});
        Check(slots.size()==1 && !slots[0].mAgent);
        for (U j=0;j<4;++j) {
            Slot copy;
            copy.mFlags35=0xa8;
            detail::CopyNavigationSlot(copy,Decode(d.src[0]));
            Dump(copy,true);
        }
    }
    void Insert(const Trial& d) {
        std::vector<Slot> slots;
        slots.reserve(d.n+d.spare);
        for (U j=0;j<d.n;++j) slots.push_back(Decode(d.src[j]));
        auto source=Decode(d.src[d.n]);
        detail::InsertNavigationSlot(slots,d.at,d.alias<d.n?slots[d.alias]:source);
        Out(slots.size());Out(slots.capacity());
        for (U j=0;j<slots.size();++j) Dump(slots[j],d.spare && j<d.n);
    }
    static void Limits() {
        Check(SimVectorCount<64>(0x3ffffff)==0x3ffffff);
        try {
            (void)SimVectorAppendCapacity<64>(0x3ffffff);
            std::abort();
        } catch (const std::length_error& e) { Check(std::string(e.what())=="vector<T> too long"); }
    }
};
} // namespace navslotvec
int main(int argc,char** argv) { return navslotvec::Run<navslotvec::Native>(argc,argv); }

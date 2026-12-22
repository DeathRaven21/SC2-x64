#include "conditionslots_fixture.h"
#include "../src/moho/AiConditionItemArchive.h"
#include "gpg/RVectorType.h"

namespace conditionslots {
using namespace Moho;
using Slots=std::vector<AiConditionItem*>;
struct Native {
    AiConditionItem pool[12];
    Slots slots;
    void Reserve(U n) { slots.reserve(SimVectorCount<4>(n)); }
    void Insert(U pos,U n,U from,U value) {
        auto* source=from<slots.size() ? slots[from]:(value ? pool+value-1:nullptr);
        ReserveConditionSlots(slots,n);
        slots.insert(slots.begin()+pos,n,source);
    }
    void Snapshot(Trace& out,const Slots& v) {
        out.Add(U(v.capacity()));out.Add(U(v.size()));
        for (auto* p:v) out.Add(p ? U(p-pool+1):0);
    }
    void Snapshot(Trace& out) { Snapshot(out,slots); }
    void Copy(Trace& out,U mode) {
        Slots copy=slots,b,empty;
        Check(copy.data()!=slots.data() && copy.size()==copy.capacity());
        Snapshot(out,copy);
        if (mode) {
            b.reserve(64);
            b.resize(mode==1 ? 1:61,copy.front());
        }
        b=copy;
        auto& alias=b;
        b=alias;
        Snapshot(out,b);
        std::fill(b.begin(),b.end(),copy.front());
        Snapshot(out,b);
        b=empty;
        Snapshot(out,b);
        Snapshot(out,copy);
    }
    static void Tokens(Trace& out,const std::string& ids) {
        std::string token;
        std::size_t pos=0;
        bool active;
        do {
            active=NextConditionUnitId(ids,pos,token);
            out.Token(token,U(pos));
        } while (active);
    }
    static void Limits() {
        Slots v(1);
        for (bool reflect:{false,true}) {
            try {
                if (reflect) gpg::RVectorType<AiConditionItem*>::CheckCount(0x40000000u);
                else ReserveConditionSlots(v,0x3fffffffu);
                Check(false);
            } catch (const std::length_error& e) {
                Check(std::string(e.what())=="vector<T> too long" && v.size()==1);
            }
        }
    }
};
} // namespace conditionslots
int main(int argc,char** argv) { return conditionslots::Cases<conditionslots::Native>(argc,argv); }

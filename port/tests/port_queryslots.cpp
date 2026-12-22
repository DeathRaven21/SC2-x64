#include "queryslots_fixture.h"
#include "../src/moho/SkirmishPositions.h"
#include "gpg/FastVector.h"
#include <algorithm>
#include <cstring>

namespace queryslots {
using namespace Moho;
using Slots=std::vector<SkirmishPositionIndex>;
struct Native {
    Slots slots;
    void Reserve(U n) { slots.reserve(SimVectorCount<12>(n)); }
    void Insert(U pos,U n,U from,U seed) {
        SkirmishPositionIndex value{int(seed)-100,int(seed%13)-4,seed*77777u};
        auto it=InsertPositionSlots(slots,pos,n,from<slots.size()?slots[from]:value);
        Check(it==slots.begin()+pos);
    }
    static void Snapshot(Digest& out,const Slots& v) {
        out.Word(U(v.capacity()));out.Word(U(v.size()));
        for (auto& item:v) out.Slot(item.jumps,item.step,item.index);
    }
    void Snapshot(Digest& out) { Snapshot(out,slots); }
    void Copy(Digest& out,U mode) {
        Slots copy=slots,b;
        Check(copy.data()!=slots.data() && copy.size()==copy.capacity());
        Snapshot(out,copy);
        if (mode) {
            b.reserve(64);
            InsertPositionSlots(b,0,mode==1?1u:61u,copy.front());
        }
        b=copy;
        auto& alias=b;
        b=alias;
        Snapshot(out,b);
        SkirmishPositionIndex raw[64]{};
        Check(copy.size()<=64);
        Check(std::copy(copy.begin(),copy.end(),raw)==raw+copy.size());
        Check(!std::memcmp(raw,b.data(),sizeof(raw[0])*copy.size()));
        try { InsertPositionSlots(b,0,0xffffffffu/12,copy.front());Check(false); }
        catch (const std::length_error&) {}
    }
    void ResetHits(Digest& out,U count) {
        gpg::fastvector_n<void*,10> hits;
        hits.resize(count,nullptr);
        out.Word(U(hits.size()));out.Word(U(hits.capacity()));
        hits.ResetStorage();
        Check(hits.empty() && hits.capacity()==10 && hits.begin()==hits.mInline);
    }
};
} // namespace queryslots
int main(int argc,char** argv) { return queryslots::Run<queryslots::Native>(argc,argv); }

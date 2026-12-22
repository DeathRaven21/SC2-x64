#include "bvser.h"
#include "../queryslots_fixture.h"
#include <cstring>

namespace queryslots {
struct Record { int jumps,step; U index; };
static_assert(sizeof(Record)==12);
struct Slots {
    U proxy=0;
    Record *first=nullptr,*last=nullptr,*end=nullptr;
    U Addr() { return P(this); }
    void Snapshot(Digest& out) {
        out.Word(first ? U(end-first):0);
        out.Word(first ? U(last-first):0);
        for (auto* it=first;it!=last;++it) out.Slot(it->jumps,it->step,it->index);
    }
};
struct Original {
    Slots slots;
    ~Original() { Release(slots,0x9213a0); }
    static void Release(Slots& v,U f) {
        Call(f,{0,0,0,0,v.Addr()});
        Check(!v.first && !v.last && !v.end);
    }
    void Reserve(U n) { Call(0x922db0,{0,slots.Addr()},{n}); }
    void Insert(U pos,U n,U from,U seed) {
        Record value{int(seed)-100,int(seed%13)-4,seed*77777u};
        U ptr=slots.first && slots.first+from!=slots.last ? P(slots.first+from):P(&value);
        Call(0x922f50,{0,n},{slots.Addr(),P(slots.first)+12*pos,ptr});
    }
    void Snapshot(Digest& out) { slots.Snapshot(out); }
    void Copy(Digest& out,U mode) {
        Slots copy,b;
        Check(Call(0x9255a0,{},{copy.Addr(),slots.Addr()})==copy.Addr());
        Check(copy.first!=slots.first && copy.last==copy.end);
        copy.Snapshot(out);
        if (mode) {
            Call(0x922db0,{0,b.Addr()},{64});
            Call(0x922f50,{0,mode==1?1u:61u},{b.Addr(),P(b.first),P(copy.first)});
        }
        Check(Call(0x925650,{b.Addr()},{copy.Addr()})==b.Addr());
        Check(Call(0x925650,{b.Addr()},{b.Addr()})==b.Addr());
        b.Snapshot(out);
        Record raw[64]{};
        U size=U(copy.last-copy.first);
        Check(size<=64);
        Check(Call(0x926af0,{},{P(copy.first),P(copy.last),P(raw)})==P(raw+size));
        Check(!std::memcmp(raw,b.first,12*size));
        Release(b,0x9220a0);
        Release(copy,0x9213a0);
    }
    void ResetHits(Digest& out,U count) {
        U storage[14]{},zero=0;
        storage[0]=storage[1]=storage[3]=P(storage+4);
        storage[2]=P(storage+14);
        Call(0x401e20,{0,0,0,0,P(storage)},{count,P(&zero)});
        out.Word((storage[1]-storage[0])/4);out.Word((storage[2]-storage[0])/4);
        Call(0x9214b0,{0,0,0,0,P(storage)});
        Check(storage[0]==storage[3] && storage[1]==storage[0] && storage[2]==P(storage+14));
    }
};
} // namespace queryslots
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return queryslots::Run<queryslots::Original>(argc,argv);
}

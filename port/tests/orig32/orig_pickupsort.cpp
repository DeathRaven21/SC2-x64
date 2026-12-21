#include "unit_runtime.h"
#include "../pickupsort_fixture.h"

namespace pickupsort {
using bvser32::Word;
struct Candidate {
    U unit=0,next=0;
    float distance=0;
    void Release() { Call(0x664000,{P(this),0}); }
};
static_assert(sizeof(Candidate)==12);
struct Original {
    U bp[actors][0xc0/4]{};
    unit32::Unit units[actors];
    Candidate input[capacity],work[capacity+1];
    U Index(U p) {
        U i=(p-4-P(units))/sizeof(unit32::Unit);
        Check(i<actors && p==units[i].Obj()+4);
        return i;
    }
    void Dump(U size) {
        unsigned expected[actors]{};
        for (U i=0;i<size;++i) {
            U id=Index(input[i].unit);
            ++expected[id];
        }
        for (U i=0;i<size;++i) {
            U id=Index(work[i].unit);
            ++expected[id];
            Record(id,work[i].distance);
        }
        for (U i=0;i<actors;++i) {
            U count=0;
            for (U p=Word(units[i].Obj()+4);p;p=Word(p+4)) {
                Check(Word(p)==units[i].Obj()+4 && ++count<=expected[i]);
                Check((p>=P(work) && p<P(work+size)) || (p>=P(input) && p<P(input+size)));
            }
            Check(count==expected[i]);
        }
    }
    void Exercise(const Trial& t) {
        U n=t.size,a=P(work),b=P(work+n),first=P(input),last=P(input+n);
        for (U i=0;i<actors;++i) {
            Word(units[i].Obj()+0x19c)=P(bp[i]);
            std::memcpy(bp[i]+0xb0/4,t.mass[i],16);
        }
        for (U j=0;j<n;++j) {
            Call(0x664000,{P(input+j),units[t.items[j].index].Obj()});
            input[j].distance=t.items[j].distance;
        }
        Check(Call(0x7004b0,{a},{first,last})==b);
        if (n>=3) Call(0x700010,{},{a,P(work+n/2),P(work+n-1),0});
        Dump(n);
        for (U j=0;j<n;++j) work[j].Release();
        Check(Call(0x700500,{a,0,first,0,last})==b);
        Call(0x700100,{},{a,b,0});
        Dump(n);
        Call(0x700970,{},{a,b,0});
        Dump(n);
        Call(0x700190,{},{a,n?P(work+n-1):a,0});
        Dump(n);
        for (U j=0;j<n;++j) work[j].Release();
        Check(Call(0x7009f0,{a},{first,last})==b);
        Call(0x6fead0,{},{a,b,t.budget,0});
        Dump(n);
        U result=0;
        Check(Call(0x700c30,{P(&result)},{a,b,P(work+n+1)})==P(&result));
        Check(result==P(work+1));
        for (U j=0;j<=n;++j) {
            if (j) Record(Index(work[j].unit),work[j].distance);
            work[j].Release();
        }
        for (U j=0;j<n;++j) input[j].Release();
        for (auto& unit:units) Check(!Word(unit.Obj()+4));
    }
};
} // namespace pickupsort
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return pickupsort::Run<pickupsort::Original>(argc,argv);
}

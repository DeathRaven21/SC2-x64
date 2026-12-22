#include "vector_length.h"
#include "vector_unwind.h"
#include "../conditionvec_fixture.h"

namespace conditionvec {
using vector32::Read;
struct Original {
    U v[4]{};
    U Size() const { return (v[2]-v[1])/16; }
    U At(U i) const { return v[1]+16*i; }
    Original(U n,U seed) {
        Reserve(n);
        for (U i=0;i<n;++i) {
            U s=seed+i,count=s%8;
            auto* row=reinterpret_cast<U*>(At(i));
            row[0]=0;
            row[1]=Call(0xefe00e,{},{4*(count+2)});
            row[2]=row[1]+4*count;
            row[3]=row[2]+8;
            for (U j=0;j<count;++j) reinterpret_cast<U*>(row[1])[j]=Value(s,j);
        }
        v[2]=At(n);
    }
    Original(const Original& other) {
        Check(Call(0x94bac0,{0,P(other.v)},{P(v)})==P(v));
    }
    void Reserve(U n) { Call(0x94a710,{0,P(v)},{n}); }
    void Insert(U at,U count,U src) {
        Call(0x94a8e0,{},{P(v),At(at),count,At(src)});
    }
    void Erase(U first,U last) {
        U next=0;
        Check(Call(0x94b1c0,{0,0,0,0,0,P(v)},{P(&next),At(first),At(last)})==P(&next));
        Check(next==At(first));
    }
    void Assign(const Original& other) {
        Check(Call(0x94bb60,{P(v)},{P(other.v)})==P(v));
    }
    void Swap(Original& other,U index) {
        Call(index?0x94b530:0x94b860,{P(v),0,P(other.v)});
    }
    static void Row(const U* row) {
        Show((row[2]-row[1])/4);Show((row[3]-row[1])/4);
        for (U p=row[1];p!=row[2];p+=4) Show(Read(p));
    }
    void Placement(U index) {
        for (U f:{0x94c6f0,0x94cce0}) {
            U copy[4]{};
            Check(!Call(f,{0,At(index)},{0}));
            Check(Call(f,{0,At(index)},{P(copy)})==P(copy));
            Check(!copy[1] || copy[1]!=Read(At(index)+4));
            Row(copy);
            Call(0x94c740,{0,0,0,0,P(copy)});
            Check(!copy[1] && !copy[2] && !copy[3]);
        }
    }
    void Trace() const {
        Show(Size());Show((v[3]-v[1])/16);
        for (U i=0;i<Size();++i) Row(reinterpret_cast<U*>(At(i)));
    }
    ~Original() {
        Call(Size()?0x949980:0x94a1d0,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    static void Limits() {
        Check(Call(0x94b200)==0x0fffffffu);
        // The empty iterator tag carries no condition data.
        Check(Call(0x94bf80,{0x76543210,0x89abcdef})==0x76543289);
        vector32::Cleanup(0x94a710,{0x94a7f1});
        vector32::Cleanup(0x94a8e0,{0x94aa56,0x94ab0d});
        vector32::Cleanup(0x94bac0,{0x94bb41});
        vector32::Cleanup(0x94bf90,{0x94bfe8});
        vector32::Cleanup(0x94cb00,{0x94cb79});
        vector32::Cleanup(0x94cbc0,{0x94cc35});
        vector32::Cleanup(0x94cef0,{0x94cf4e});
        vector32::Cleanup(0x94cf80,{0x94cfd8});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x94aba0);
        Check(vector32::captured);
    }
};
} // namespace conditionvec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return conditionvec::Cases<conditionvec::Original>(argc,argv);
}

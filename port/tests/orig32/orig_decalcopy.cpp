#include "decal_info.h"
#include "../decalcopy_fixture.h"

namespace decalcopy {
using namespace bvser32;
static void Record(U p,Data d,U j) {
    Verify(p,d,j);
    decal::Add(Word(p+0x84));decal::Add(Word(p+0x8c));
    decal::Name(String(p+0x24));decal::Name(String(p+0x40));decal::Name(String(p+0x68));
}
template<class F> static void Walk(U p,U head,const F& f) {
    if (p==head) return;
    Walk(Word(p),head,f);
    f(Word(p+12));
    Walk(Word(p+8),head,f);
}
static void Test(Data d) {
    constexpr U size=0x90;
    static_assert(sizeof(Info)==size);
    U n=d.Count();
    Info src[9],run[9];
    U first=P(src),last=first+size*n,dst=P(run);
    for (U i=0;i<=n;++i) Fill(first+size*i,d,i);
    U storage[36*9]{},tmp=P(storage);
    Call(d.i%2 ? 0x8b4ec0:0x8b5750,{0,tmp,0,0,0,first});
    Record(tmp,d,0);
    Call(0x871c90,{tmp});
    U input[]{0,first,last,last},copy[4]{},other[4]{},deep[4]{};
    Check(Call(0x8b5b30,{},{P(copy),P(input)})==P(copy));
    U swap=d.i%2 ? 0x8b5210:0x8b5950;
    Call(swap,{P(copy),0,P(copy)});
    Call(swap,{P(copy),0,P(other)});
    Check(!copy[1] && other[2]-other[1]==n*size);
    Call(0x8b5b30,{},{P(deep),P(other)});
    for (U i=0;i<n;++i) Record(other[1]+size*i,d,i);
    Call(0x871d90,{0,0,0,0,P(other)});
    for (U i=0;i<n;++i) Record(deep[1]+size*i,d,i);
    Call(0x871d90,{0,0,0,0,P(deep)});
    if (n) {
        Call(0x8b5510,{first,dst},{dst+n*size});
        for (U i=0;i<n;++i) Record(dst+size*i,d,0);
        Check(Call(0x8b63c0,{first,dst},{last})==dst+n*size);
        Check(Call(0x8b5540,{dst+n*size,dst+(n+1)*size},{dst})==dst+size);
        for (U i=0;i<n;++i) Record(dst+size*(i+1),d,i);
    }
    Call(d.i%2 ? 0x8b54e0:0x8b63f0,{0,0,tmp},{first,last});
    for (U i=0;i<n;++i) {
        Record(tmp+size*i,d,i);
        Call(0x871c90,{tmp+size*i});
    }
    U a[]{0,first,n},b[3]{};
    Call(0x8b5a00,{0,P(a),P(b)});
    Check(!a[1] && !a[2] && b[1]==first && b[2]==n);
    decal::Add(b[2]);
    U markers[13]{},expires[3]{};
    Call(0x8b1d40,{0,0,0,0,P(expires)});
    for (U j=0;j<11;++j) {
        U key=Tick(d.i,j),bucket=Call(0x8b1d70,{0,P(expires)},{P(&key)});
        for (U k=0;k<Count(d.i,j);++k) {
            U item=P(markers+Member(d.i,j,k)),out[2]{};
            Call(0x8b2440,{bucket},{P(out),P(&item)});
            Check(Word(out[0]+12)==item);
        }
        U pair[4]{key};
        Call(0x8b3d50,{},{P(pair+1),bucket});
        Check(pair[2]!=Word(bucket+4) && pair[3]==Word(bucket+8));
        decal::Add(pair[3]);
        Walk(Word(pair[2]+4),pair[2], [&](U p){ decal::Add((p-P(markers))/4); });
        if (j%2) Call(0x8b26c0,{P(pair)});
        else Call(0x8b3330,{P(pair+1)});
        Check(!pair[2] && !pair[3] && Word(bucket+8)==std::min(13u,Count(d.i,j)));
    }
    decal::Add(expires[2]);
    Walk(Word(expires[1]+4),expires[1],[](U key){ decal::Add(key); });
    Call(d.i%2 ? 0x8b1eb0:0x8b2cc0,{P(expires)});
}
} // namespace decalcopy

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return decalcopy::Cases(argc,argv,decalcopy::Test);
}

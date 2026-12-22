#pragma once
#include <cstdio>
#include <cstdlib>
#include <cwchar>

namespace renview {
using U=unsigned;
struct Size { int width,height; };
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Created(bool parent,int id,int x,int y,int w,int h,int style,const wchar_t* name) {
    Check(id==-1 && x==-1 && y==-1 && !style);
    std::printf(" W%u,%d,%d,%ls",unsigned(parent),w,h,name);
}
inline void Released(U tag) { std::printf(" R%u",tag); }
inline void Describe(bool dual,U heads,int quality,int fidelity,bool empty,bool stencil,
                     bool texture,int size,bool hasBatch) {
    std::printf(" F%d,%u,%d,%d,%d,%d,%d,%d,%d",
                dual,heads,quality,fidelity,empty,stencil,texture,size,hasBatch);
}
template<class Host> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    Host h;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Size size{int((i*731)%2119)-1,int((i*193)%1301)-1};
        h.Create(i&4,i&2,i%3?"Scene":"primary display",size,i&1);
        h.Describe();
        for (U k=0;k<12;++k) if (!((i*13+k*37)%5)) h.Place(k,k+3);
        if (i&8) h.Batches();
        if (i&16) h.ClearShadow();
        if (i&32) h.ClearBatches();
        h.Destroy(i);
        h.Owners(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace renview

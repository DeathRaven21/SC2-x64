#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace placementmap {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"placement map %d\n",line);std::abort(); }
}
inline void Release(U index) { std::printf("-%x",index); }
template<class Host> int Cases(int argc,char** argv) {
    U trials=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<trials;++i) {
        U state=i+0xa52660;
        auto rnd=[&](U range){state=state*1664525u+1013904223u;return (state>>8)%range;};
        std::printf("%x:",i);
        Host h;
        const U top[]={0,1,0x7fffffff,0x80000000,0xfffffffe,0xffffffff};
        const U n=i%32;
        for (U j=0;j<n;++j) {
            const U kind=rnd(4);
            U key=kind==0?top[rnd(6)]:kind==1?j:kind==2?~j:rnd(20);
            U index=rnd(20);
            auto added=h.Insert(key,index);
            std::printf("%c%x",added?'+':'=',h.Find(key));
            Check(!h.Insert(key,(index+1)%20));
        }
        std::printf("?%x",h.Find(top[rnd(6)]));
        h.Trace();
        if (i&2) h.Copy();
        h.Swap(i&4);
        U size=h.Size();
        U first=rnd(size+1),last=first+rnd(size+1-first);
        if (i%9==0) { first=0;last=size; }
        h.Erase(first,last);
        h.Trace();
        h.Swap(false);
        h.Trace();
        if (i&8) h.Assign(i&16);
        h.DropReferences();
        size=h.Size();
        first=rnd(size+1);last=first+rnd(size+1-first);
        h.Erase(first,last);
        h.Trace();
        h.Finish();
        std::puts("");
    }
    Host::Limits();
    return 0;
}
} // namespace placementmap

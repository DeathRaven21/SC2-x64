#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace uihandleowners {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"handle owners %d\n",line);std::abort(); }
}
inline void Release(U index) { std::printf("-%x",index); }
template<class Host> int Cases(int argc,char** argv) {
    const U trials=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<trials;++i) {
        U state=i+0xa5d3b0;
        auto rnd=[&](U range){state=state*1664525u+1013904223u;return (state>>8)%range;};
        std::printf("%x:",i);
        const U n=i%40,pairs=rnd(24);
        Host h;
        h.Reserve(pairs+(i&1));
        for (U j=0;j<pairs;++j) {
            const U a=rnd(20),b=rnd(20);
            h.Append(a,b);
        }
        for (U j=0;j<n;++j) {
            const U kind=rnd(4);
            const U key=kind==0?rnd(5):kind==1?j:kind==2?~j:rnd(80);
            std::printf("%c",h.Insert(key,rnd(20))?'+':'=');
        }
        h.Trace();
        h.DropReferences();
        const U size=h.Size();
        U first=rnd(size+1),last=first+rnd(size+1-first);
        if (i%11==0) { first=0;last=size; }
        h.Erase(first,last);
        h.Trace();
        if (i&2) h.DropPairs();
        h.Finish();
        std::puts("");
    }
    Host::Limits();
    return 0;
}
} // namespace uihandleowners

#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace placement {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"placement vectors %d\n",line);std::abort(); }
}
inline void Release(U index) { std::printf("-%x",index); }
template<class Host> int Cases(int argc,char** argv) {
    U trials=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<trials;++i) {
        U state=i+0xa515f0;
        auto rnd=[&](U range){state=state*1103515245u+12345u;return (state>>10)%range;};
        std::printf("%x:",i);
        for (U kind=0;kind<3;++kind) {
            Host h(kind);
            U n=0;
            for (U step=0;step<32;++step) {
                const U selector=rnd(9),at=rnd(n+1);
                if (kind==1 && selector==0) h.Reserve(rnd(35));
                else if (kind==0 && selector==0) {
                    n=rnd(18);
                    h.Resize(n,rnd(13));
                } else if (kind!=2 && selector==1) {
                    h.Append(rnd(n+13));
                    ++n;
                } else if (n && selector<4) {
                    U end=at+rnd(n+1-at);
                    h.Erase(at,end);
                    n-=end-at;
                } else {
                    U count=kind==1?1:rnd(5);
                    h.Insert(at,count,rnd(n+13));
                    n+=count;
                }
                if (step%8==7) h.Trace(n);
            }
            h.Finish();
            std::putchar('|');
        }
        std::puts("");
    }
    Host::Limits();
    return 0;
}
} // namespace placement
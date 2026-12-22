#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace econcache {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"economy cache %d\n",line);std::abort(); }
}
struct Entry { float duration,elapsed;U unit,label; };
inline U Bits(float f) { U x;std::memcpy(&x,&f,4);return x; }
inline void Print(const Entry& v) {
    std::printf("%x.%x.%x.%x,",Bits(v.duration),Bits(v.elapsed),v.unit,v.label);
}
template<class Host> int Cases(int argc,char** argv) {
    const U trials=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<trials;++i) {
        U state=i+0xa5be70;
        auto rnd=[&](U range){state=state*1664525u+1013904223u;return (state>>8)%range;};
        std::printf("%x:",i);
        Host h;
        const U top[]={0,1,0x7fffffff,0x80000000,0xfffffffe,0xffffffff};
        const U n=i%40;
        auto key=[&](U j) { U kind=rnd(4);return kind==0?top[rnd(6)]:kind==1?j:kind==2?~j:rnd(20); };
        for (U j=0;j<n;++j) {
            const U k=key(j);
            Entry v{float(int(rnd(1000))-500)*.25f,float(rnd(48))*.125f,rnd(40),rnd(65536)};
            if (rnd(2)) h.Get(k,v);
            else h.Insert(k,v,rnd(h.Size()+1));
            h.Find(k);
        }
        h.Trace();
        for (U j=0;j<4;++j) {
            U k=key(j);
            h.Find(k);
            std::printf("-%x",h.Remove(k));
        }
        U size=h.Size(),first=rnd(size+1),last=first+rnd(size+1-first);
        if (i%11==0) { first=0;last=size; }
        h.Erase(first,last);
        if (h.Size()) h.Erase(rnd(h.Size()));
        h.Trace();
        if (i&2) h.Clear();
        std::printf(" %x\n",h.Size());
    }
    Host::Limits();
    return 0;
}
} // namespace econcache

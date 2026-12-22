#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace scenecustom {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"scene custom %d\n",line);std::abort(); }
}
inline U Bits(float value) { U bits;std::memcpy(&bits,&value,4);return bits; }
inline void Focus(int index,bool keys) { std::printf(" f%d%d",index,int(keys)); }
inline void Range(U axis,bool scroll,const float* value) {
    std::printf(" a%u:%d",axis,int(scroll));
    for (int i=0;i<4;++i) std::printf("/%x",Bits(value[i]));
}
inline void Draw(U id,bool empty) { std::printf(" d%u:%d",id,int(empty)); }

template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    Probe p;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        p.Begin(i);
        p.Acquire(1,i&4);
        p.Acquire(i%2,i&8);
        p.Release((i/2)%2);
        p.Release(i%2);
        p.Scroll(i%4,float(int(i%87)-42));
        p.Paint((i/3)%8,(i/7)%8);
        p.Paint(i%8,(i/11)%8);
        p.End();
        std::puts("");
    }
    return 0;
}
} // namespace scenecustom
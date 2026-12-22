#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace targettest {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"scene target check %d\n",line);std::abort(); }
}
struct Trace {
    unsigned attempts=0,failures=0,objects=0,releases=0;
    unsigned Create(U width,U height,U format,U asTexture,U sample,U quality,U extra) {
        Check(format==2 && asTexture==1 && !sample && !quality && !extra);
        bool fail=(failures>>(attempts++%8))&1;
        std::printf(" C%u,%u,%u",width,height,!fail);
        return fail ? 0:++objects;
    }
    void Release(unsigned tag) {
        Check(tag && tag<=objects);
        std::printf(" D%u",tag);
        ++releases;
    }
};
template<class Host> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host(i&1);
        U w=(i*17)%127+1,h=(i*41)%137+1;
        std::printf("%u",i);
        host.trace.failures=i>>1;
        host.Set(false,2,w,h);
        host.State();
        host.Set(true,2,w,h);
        host.State();
        host.trace.failures=0;
        host.Set(true,2,h,w);
        host.State();
        host.Set(true,(i>>3)&1,w,h);
        host.State();
        host.Allocate(int(w)-60,int(h)-50);
        host.State();
        host.Allocate(1024,512);
        host.State();
        host.Release();
        host.Release();
        host.State();
        Check(host.trace.releases==host.trace.objects);
        std::puts("");
    }
    return 0;
}
} // namespace targettest

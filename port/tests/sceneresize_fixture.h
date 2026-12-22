#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace resize {
using U=unsigned;
using Callback=void(*)();
inline U step=0;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Change(U i,bool enable);
template<U Index> void Invoke();
inline constexpr U count=9;
inline Callback functions[count]{Invoke<0>,Invoke<1>,Invoke<2>,Invoke<3>,Invoke<4>,
                                 Invoke<5>,Invoke<6>,Invoke<7>,Invoke<8>};
template<U Index> void Invoke() {
    // Normalize by code address on each architecture.
    U id=U(std::find(functions,functions+count,Invoke<Index>)-functions);
    std::printf(" N%u",id);
    if (step%count==id) {
        Change((id+1)%count,false);
        Change((id+2)%count,true);
    }
}
inline void Arrange(U layer,int width,int height) {
    std::printf(" L%u,%d,%d",layer,width,height);
    if (layer==2 && !(step%7)) Change(layer,true);
}
template<class Host> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):1024;
    std::sort(functions,functions+count,[](Callback a,Callback b) {
        return reinterpret_cast<std::uintptr_t>(a)<reinterpret_cast<std::uintptr_t>(b);
    });
    Host h;
    U state=0xb26f50;
    auto next=[&] { state=state*1664525+1013904223;return state>>12; };
    for (;step<n;++step) {
        std::printf("%u",step);
        if (!(step%16)) for (U i=0;i<count;++i) Change(i,true);
        if (step%16==1) for (U i=0;i<count;++i) Change(i,false);
        else for (U i=0;i<step%9;++i) {
            U k=next()%count;
            bool add=next()&1;
            Change(k,add);
            if (i%3==0) Change(k,add);
            if (i%3==1) Change(k,!add);
        }
        U views=next()%4;
        int w=int(next()%2201)-100,hgt=int(next()%1401)-100;
        h.Resize(views,w,hgt);
        if (!(step%5)) h.Resize(0,1280,720);
        std::putchar('\n');
    }
    return 0;
}
} // namespace resize

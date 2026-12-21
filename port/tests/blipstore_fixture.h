#pragma once
#include <cstdio>
#include <initializer_list>
#include <cstdlib>
#include <cstring>

namespace blipstore {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Out(U value) { std::printf(" %x",value); }
inline U Bits(float value) { U u; std::memcpy(&u,&value,sizeof u);return u; }

struct Row {
    U visible,flags,mesh,scm,first,last,hp,max,progress,dead;
    void Show() const {
        for (auto x:{visible,flags,mesh,scm,first,last,hp,max,progress,dead}) Out(x);
    }
    static Row Sample(U i,U j) {
        U seed=0xfb1d7589u*i+0xf0f0123u*j;
        return {seed&1,seed,(seed>>3)&7,(seed>>1)&1,(seed>>6)&1,(seed>>5)&1,
            Bits(float(int(seed%1100)-100)*.125f),Bits(float(seed%500)*.25f),
            Bits(float(seed%32)*.03125f),(seed>>9)&1};
    }
};

template<class Host> int Run(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Host h;
        h.Counter(i%11);
        const U size=i%9,room=(i/9)%4==0?0:20;
        h.Start(0,size,room);
        h.Show(0);
        h.Start(1,(i/7)%5,(i&2)?20:0);
        for (U j=0;j<size;++j) h.Set(j,Row::Sample(i,j));
        h.Copy();
        h.Show(2);
        h.Assign(1,0);
        h.Show(1);
        if (size) h.Insert(i%(size+1),(i/11)%5,(i/5)%size);
        h.Show(0);
        h.Resize(0,(i/3)%12);
        h.Show(0);
        h.Assign(0,0);
        h.Assign(2,0);
        h.Show(2);
        h.Resize(0,0);
        h.Assign(1,0);
        h.Show(1);
        h.End();
        h.Contacts(i);
        std::puts("");
    }
    return 0;
}
} // namespace blipstore

#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace researchvec {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf("%x ",x); }

template<class Driver> int Run(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):512;
    U seed=0xb951a3u;
    auto draw=[&] { seed=1664525u*seed+1013904223u;return seed>>8; };
    for (U i=0;i<n;++i) {
        Driver d(i);
        Show(i);
        for (U j=0;j<19;++j) {
            U old=d.Size(),index=draw()%(old+1),count=draw()%5;
            std::vector<std::uintptr_t> first;
            for (U k=0;k<old;++k) first.push_back(d.First(k));
            if (!j || j%6==0) d.Resize(draw()%11);
            else if (j%4==0) d.Erase(index,index+draw()%(old-index+1));
            else {
                U src=old && draw()%3 ? draw()%old:~0u;
                d.Insert(index,count,src);
                Check(d.Size()==old+count);
                for (U k=0;k<old;++k)
                    Check(d.First(k<index?k:k+count)==first[k]);
            }
            if (d.Size()) d.Remove(draw()%d.Size(),draw());
            Show(d.Size());Show(d.Capacity());
            for (U k=0;k<d.Size();++k) d.Dump(k);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace researchvec

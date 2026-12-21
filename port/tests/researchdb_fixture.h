#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace researchdb {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf("%x ",x); }
inline constexpr U maxEntries=20;

template<class Driver> int Cases(int n) {
    U seed=0x7a0dc94eu;
    auto next=[&] { seed=seed*1664525+1013904223;return seed>>8; };
    for (int i=0;i<n;++i) {
        Driver d;
        Show(i);
        U count=3+next()%(maxEntries-4);
        for (U j=0;j<count;++j) {
            U id=j%3==0 ? ~0u : (j<<24)|next();
            auto army=j&1;
            d.Create(j,id,army,next(),next(),next()%2);
            if (j%5==3) continue;
            d.Attach(j,army,j%3 ? -1:0);
        }
        d.Status();
        d.Update(false);
        d.Update(false);
        for (U j=0;j<count;++j) if (j%5!=3) {
            auto action=next()%6;
            if (action==0) d.Change(j,next());
            if (action==1 || action==2) d.Detach(j,j&1);
            if (action==2) d.Attach(j,1-(j&1),-1);
        }
        d.Update(i%2!=0);
        d.Status();
        d.Blank();
        d.Drain();
        d.Cancel(0x30000000u+next());
        d.Update(false);
        if ((i%8)==0) {
            for (int k=0;k<100;++k) d.Update(false,false);
            d.Create(count,~0u,0,14,5,1);
            d.Update(false);
        }
        d.End();
        std::puts("");
    }
    return 0;
}
} // namespace researchdb

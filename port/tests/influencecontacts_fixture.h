#pragma once
#include "influence_fixture.h"

namespace influence {
constexpr int nArmies=4,viewer=1,nUnits=48,nTypes=16,cols=4,rows=3;
inline U Id(int j) { return 0x30000000u+(U(j/12)<<20)+13*j+2; }
inline int Ordinal(int j) { return j*43+7; }
inline float Cost(int j) { return j%5==0 ? -1.f:j%4==0 ? 0.f:2.f; }
inline int Motion(int j) { return j%11; }
inline bool Flies(int j) { return j%5==2; }
inline int Air(int j) { return j*2317-197; }
inline int Surface(int j) { return 300-j*723; }
inline int Economy(int j) { return 3+j*71; }

template<class Driver> int Updates(U n) {
    Driver d;
    for (int i=0;i<cols*rows;++i) for (int a=0;a<nArmies;++a) {
        auto c=d.ScoresAt(i,a);
        for (int k=0;k<10;++k) {
            c.observed[k]=S(21+i*31-k);
            c.assigned[k]=S(1000+a*13+k*37);
            c.decay[k]=.75f*float(a+k);
        }
    }
    // Insert the first group into the same cell to exercise both tree shapes.
    for (int j=0;j<nUnits;++j) d.Add(Id(j),{1,2,3},j%nTypes);
    d.Add(0x3ff00001,{0,2,3},1);
    d.Erase(0x3ff00001);
    static constexpr U layer[]{0,1,2,4,8,16};
    U seed=0x4079f153;
    auto next=[&]{ seed=seed*1664525+1013904223;return seed>>3; };
    for (U t=0;t<n;++t) {
        Show(t);
        d.DisableArmy(3,t%143==29);
        for (int j=0;j<nUnits;++j) {
            bool hidden=next()%7==1;
            bool dead=next()%13==1;
            U flags=next()%32;
            U level=layer[(j+t)%6];
            if (t%143==30) { hidden=false;dead=false;flags=4; }
            d.Status(j,hidden,dead,level,flags);
        }
        if (t%143==30) d.Add(Id(42),{110,5,42},8);
        if (t%143<31) {
            for (unsigned k=0;k<15;++k) {
                int j=int(next()%nUnits),bp=int(next()%nTypes);
                Point p{float(int(next()%156)-14),float(k),float(int(next()%112)-6)};
                U op=next()%7;
                if (op==0) d.Erase(Id(j));
                else if (op<3) d.Add(Id(j),p,bp);
                else d.Refresh(Id(j),p,bp);
                if (op==6) d.Refresh(Id(j),p,(bp+1)%nTypes);
            }
        }
        d.Update();
        int total=0;
        for (int j=0;j<nUnits;++j) total+=d.Describe(j);
        Require(total==d.Count());
        Show(total);
        for (int i=0;i<cols*rows;++i) for (int a=0;a<nArmies;++a) {
            auto s=d.ScoresAt(i,a);
            for (int k=0;k<10;++k) Show(std::uint16_t(s.observed[k]));
            Show(s.assigned[0]);
        }
        std::puts("");
    }
    return 0;
}
} // namespace influence

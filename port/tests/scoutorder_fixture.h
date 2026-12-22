#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace scoutorder {
using U=std::uint32_t;
struct Point { float x,y,z; };
struct Entry { U radar,sonar,los;Point p; };
struct Trial {
    U i;
    U Count() const {
        constexpr U sizes[]{0,1,2,3,12,31,32,33,37,40,41,42,45,64,65,93,102,127,193,237};
        return sizes[i%20];
    }
    U Budget() const {
        constexpr U budgets[]{0,1,2,7};
        return (i/20)%5==4 ? Count():budgets[(i/20)%5];
    }
    Point Origin() const { return {float(i%37),-10,float(i%67)}; }
    Entry At(U n) const {
        Point p=Origin();
        U hash=1664525u*(i*101+n)+1013904223u;
        p.x+=float(int(hash%53)-26);
        p.z+=float(int(hash/251%53)-26);
        p.y=float(n);
        U radar=0,los=0;
        switch (i/100%8) {
        case 0: radar=hash%1300;los=(hash>>13)%800;break;
        case 1: radar=n*301;break;
        case 2: los=~(n*301);break;
        case 3: radar=300*(n%4);los=301*(n%3);break;
        case 4: p.x=Origin().x+float(n%3+9);p.z=Origin().z;break;
        case 5: radar=hash;los=~hash;break;
        case 6: p.x=Origin().x;p.z=Origin().z;break;
        default: los=hash%303;break;
        }
        return {radar,n,los,p};
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1600;
    for (U i=0;i<n;++i) {
        Trial t{i};
        Driver d(t);
        d.Sort(t);
        std::printf("%u",i);
        for (U j=0;j<t.Count();++j) {
            auto item=d.At(j);
            if (item.sonar>=t.Count()) std::abort();
            auto expected=t.At(item.sonar);
            if (item.radar!=expected.radar || item.los!=expected.los || item.p.x!=expected.p.x ||
                item.p.y!=expected.p.y || item.p.z!=expected.p.z) std::abort();
            std::printf(" %u",item.sonar);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace scoutorder

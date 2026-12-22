#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace defensesort {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x ",n); }
struct Position { float x,y,z; };
struct Sample {
    U n;
    U Mode() const { return n%3; } // air, land, naval
    U Count() const {
        constexpr U sizes[]{0,1,2,3,14,31,32,33,34,39,40,41,42,60,64,85,128,129,179,231};
        return sizes[n/3%20];
    }
    U Budget() const {
        switch (n/60%5) {
        case 0:return Count();
        case 1:return 0;
        case 2:return 1;
        case 3:return 2;
        default:return 5;
        }
    }
    Position Origin() const { return {float(n%117)+.5f,float(n%97),float(n%53)-16.f}; }
    Position At(U i) const {
        auto p=Origin();
        U hash=1664525u*(i*71+n)+1013904223u;
        p.y+=float(int(hash%12513)-6256);
        switch (n/300%6) {
        case 0:p.x+=float(int(hash%11)-5);p.z+=float(int((hash>>13)%7)-3);break;
        case 1:p.x+=float(i);break;
        case 2:p.z-=float(Count()-i);break;
        case 3:p.x+=i%2 ? 2.f:-2.f;break;
        case 4:p.x+=float(int(i%19)-9)*.0625f;break;
        default:p.x+=float(hash>>17);p.z-=float(hash&65535)*.25f;break;
        }
        return p;
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U cases=argc>1?std::atoi(argv[1]):1800;
    for (U i=0;i<cases;++i) {
        Sample s{i};
        U n=s.Count();
        Driver d(s);
        Show(i);
        if (n) {
            Show(d.Before(0,n-1));
            Show(d.Before(n-1,0));
            Show(d.Before(0,0));
        }
        d.Sort();
        for (U k=0;k<n;++k) Show(d.At(k));
        for (U k=0;k+1<n;++k) Check(!d.Before(k+1,k));
        std::reverse(d.order.begin(),d.order.begin()+n);
        d.Pop();
        for (U k=0;k<n;++k) Show(d.At(k));
        std::putchar('\n');
    }
    return 0;
}
} // namespace defensesort

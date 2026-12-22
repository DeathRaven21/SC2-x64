#pragma once
#include "float_fixture.h"
#include <algorithm>

namespace linegroups {
using U=unsigned;
constexpr U owners=23;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"line groups %u\n",line); std::abort(); }
}
inline void Print(U n) { std::printf(" %x",n); }
template<class Driver> int Run(int argc,char** argv) {
    Driver::CheckErrors();
    floats::Random r{0xd7efe8c1};
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        std::printf("%x",i);
        Driver d;
        for (U pass=0;pass<3;++pass) {
            for (U j=0;j<32;++j) {
                U id=i%4==0 ? j%owners:i%4==1 ? owners-1-j%owners:r.Next()%owners;
                U texture=(j+pass)%6+1;
                U edge=1+r.Next()%1023;
                if (j%5==0) Print(d.Insert(id,texture,edge));
                else d.Append(id,texture,edge);
            }
            d.Show();
            U a=r.Next()%(d.Size()+1),b=r.Next()%(d.Size()+1);
            if (i%7==2) { a=0;b=d.Size(); }
            d.Erase(std::min(a,b),std::max(a,b));
            d.Show();
        }
        std::puts("");
    }
    return 0;
}
} // namespace linegroups

#pragma once
#include "float_fixture.h"

namespace upgradequeue {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Emit(U from,U to) { std::printf(" %08x/%08x",from,to); }
template<class Driver> int Run(int argc,char** argv) {
    floats::Random random{0x7d9f20};
    U trials=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<trials;++i) {
        U caps[]{0,1,2,3,5,8,17,32};
        Driver q(caps[i%8]);
        U n=0;
        for (U j=0;j<1+i%37;++j) {
            if (j==12 && (i&1)) {
                q.Show(n);
                q.Clear();
                n=0;
            }
            U mode=(i+j)%6;
            U at=mode<2 ? n : mode==2 ? 0 : mode==3 ? n : random.Next()%(n+1);
            U source=(n && (mode==1 || mode==4 || mode==5)) ? random.Next()%n:n;
            U from=j%5==0 ? 0u:random.Next(),to=j%3==0 ? ~0u:j%3==1 ? from:random.Next();
            q.Push(mode<2,n,at,source,from,to);
            ++n;
            std::printf("%u,",q.Capacity());
        }
        q.Show(n);
        std::putchar('\n');
    }
    Driver::Finish();
    return 0;
}
} // namespace upgradequeue

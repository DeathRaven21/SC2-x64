#pragma once
#include "float_fixture.h"

namespace guardselection {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { Check(n<27);std::putchar('A'+n); }
template<class Host> int Run(int argc,char** argv) {
    floats::Random r{0xa304e0};
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Host h;
        h.Copy(0);
        for (U j=0;j<38;++j) {
            U key=i%4==0?j%24:i%4==1?23-(j%24):r.Next()%24;
            h.Add(key,j%7==1?0:1+r.Next()%24);
            if (j%9==2) h.Expire(r.Next()%24);
            if (j==10 || j==25) {
                h.Copy((i+j)%24);
                h.Trace();
            }
        }
        h.Trace();
        std::putchar('\n');
    }
    Host::Limits();
    return 0;
}
} // namespace guardselection
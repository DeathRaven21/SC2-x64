#pragma once
#include "float_fixture.h"

namespace graphbuckets {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U value) { Check(value<=25); std::putchar('A'+value); }
template<class Host> int Run(int argc,char** argv) {
    floats::Random r{0x85c617fa};
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Host v(i%4);
        auto trace=[&] {
            std::printf(" %u/%u:",v.Size(),v.Capacity());
            v.Trace();
        };
        v.Assign(1+i%32,r.Next()%26,false);
        for (U j=0;j<v.Size();++j) v.Set(j,r.Next()%26);
        trace();
        v.Assign(1+i%13,r.Next()%v.Size(),true);
        for (U step=0;step<14;++step) {
            U at=r.Next()%(v.Size()+1),n=r.Next()%8;
            if (step==2) at=v.Size();
            if (step==3) at=0;
            bool alias=(r.Next()&1) && v.Size();
            U source=r.Next()%(alias?v.Size():26);
            if (step==5) v.Assign(i%8,source,alias);
            else v.Insert(at,n,source,alias);
            if (v.Size()) v.Set(r.Next()%v.Size(),r.Next()%26);
            trace();
        }
        std::putchar('\n');
    }
    Host::Limits();
    return 0;
}
} // namespace graphbuckets

#pragma once
#include "float_fixture.h"

namespace lineedges {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U value) { Check(value<27); std::putchar('A'+value); }
template<class Host> int Run(int argc,char** argv) {
    floats::Random r{0x95ae47c1};
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Host a;
        U n=i%26;
        for (U j=0;j<n;++j) a.Append(r.Next()%27,false);
        Host b(a);
        a.Trace();
        b.Trace();
        for (U j=0;j<20;++j) {
            Host& v=j%2?b:a;
            bool alias=v.Size() && (r.Next()&1);
            U src=r.Next()%(alias?v.Size():27);
            if (j%3==0) v.Append(src,alias);
            else {
                U at=j%7==0?v.Size():r.Next()%(v.Size()+1);
                v.Insert(at,src,alias,j&4);
            }
            v.Trace();
        }
        a.CopyWords(r.Next()%(a.Size()+1));
        std::putchar('\n');
    }
    Host::Limits();
    return 0;
}
} // namespace lineedges
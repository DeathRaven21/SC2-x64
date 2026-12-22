#pragma once
#include "camref_fixture.h"
#include "float_fixture.h"

namespace camweak {
using camref::Check;
using camref::U;
using floats::Print;
constexpr U owners=7;
constexpr U local=40;
template<class Host> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0x9c6250};
    for (U i=0;i<count;++i) {
        Host h;
        Print(i);
        U size=0;
        for (U step=0;step<=i%10;++step) {
            U ids[24],n=1+random.Next()%24,at=random.Next()%(size+1);
            for (U j=0;j<n;++j) ids[j]=random.Next()%(owners+1);
            h.Insert(at,ids,n);
            size+=n;
            if (step%3==1) {
                U start=random.Next()%size;
                U len=1+random.Next()%(size-start);
                if (len>12) len=12;
                h.Repeat(random.Next()%(size+1),start,len);
                size+=len;
            }
            if ((i+step)%5==1) h.Expire((i+step)%owners);
            h.Report(size);
            std::puts("");
        }
        h.Collections(i);
        h.Report(size);
        h.Clear();
        h.Report(0);
        std::puts("");
    }
    return 0;
}
} // namespace camweak

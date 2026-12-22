#pragma once
#include <cstdio>
#include <cstdlib>

namespace flagplatoon {
using U=unsigned;
template<class D> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        D d;
        for (U j=0;j<3;++j) d.Add(j,(i+j)%6,(i>>(4+j))&1);
        for (U j=0;j<4;++j) {
            U group=(j+i/8)%4;
            if (group<3) d.Assign(group,(i+group)%6,j);
            if (i&(1u<<j)) d.Select(j);
        }
        d.Execute();
        d.Trace();
        d.SelectRemaining(i%4);
        d.Execute();
        d.Trace();
    }
    return 0;
}
} // namespace flagplatoon

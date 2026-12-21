#pragma once
#include "sticommand_fixture.h"
#include "float_fixture.h"

namespace sounds {
using sticmd::Check;
using sticmd::Show;
using sticmd::U;
using sticmd::Value;
using sticmd::Float;
using sticmd::Payload;
using floats::Bits;
using floats::FromBits;

inline std::string Name(U i) {
    constexpr U lengths[]{0,1,8,15,16,17,31,32,103,256};
    std::string s(lengths[i%10],' ');
    for (U j=0;j<s.size();++j) s[j]=char(33+Value(i,j)%90);
    return s;
}

template<class Driver> void Cases(U n) {
    for (U i=0;i<n;++i) {
        Driver d;
        d.Reserve(i%3==0 ? 0 : i%9);
        for (U j=0;j<10;++j) {
            U r=Value(i,j);
            if (j==4) d.Reserve(i%13);
            d.Add(i*10+j,(r>>8)%4,(r>>19)%(j+1),j && r%3==0);
            d.Counts();
        }
        d.Reserve(i%2 ? 17 : 3);
        d.Counts();
        d.Results(i);
        std::putchar('\n');
    }
}
} // namespace sounds

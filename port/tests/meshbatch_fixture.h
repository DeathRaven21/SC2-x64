#pragma once
#include "scm_fixture.h"
#include <array>

namespace meshbatch {
using namespace scmtest;
constexpr const char* paths[]{"/root.scm","/models/secondary/low.scm"};
inline U api,limit,uploaded;
inline bool supported,enabled;
inline void GenerateModel(U i) {
    Generate(trial+43*i);
    if (i && trial%7==2) file[64]='J';
}
inline void Status(const U* stats,const U* begin,U n) {
    for (U i=0;i<7;++i) std::printf(" %u",stats[i]);
    Check(n==stats[3]);
    std::putchar('/');
    for (U j=0;j<n;++j) std::printf("%u,",begin[j]);
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        api=1+trial%2;
        limit=trial%3 ? 17+(trial*137)%8000 : 0xffff;
        enabled=trial%9!=3;
        supported=trial%13!=1;
        uploaded=0;
        Driver d;
        d.Create(false,0,1);
        d.Create(true,1,2);
        d.Create(true,trial%3,1);
        d.Create(true,0,0);
        d.Create(true,0,1);
        std::printf(" %u\n",uploaded);
    }
    Driver::Finish();
    return 0;
}
} // namespace meshbatch

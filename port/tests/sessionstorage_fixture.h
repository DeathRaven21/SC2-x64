#pragma once
#include <cstdio>
#include <cstdlib>
namespace sessionstorage {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Backend> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    Backend subject;
    for (int i=0;i<n;++i) {
        U a=U(i)*0x43ed957bu+0x700381eeu,b=U(i)*0xaf54730du+0x1080839au;
        subject.Reset(a,b,U(i)%7,U(i/7)%17);
        subject.Empty(a,b);
        subject.Owner(i&1,i&2);
        std::puts("");
    }
    return 0;
}
} // namespace sessionstorage

#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace ordergroups {
using U=std::uint32_t;
inline void Check(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"ordergroups at %u\n",line);
        std::abort();
    }
}

// Selections overlap. The digits in each actor's trace identify all of
// its weak links, newest first. Self-assignment keeps their exact order.
template<class Host> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):1024;
    U state=0xa8c890;
    auto next=[&]() { state=1664525*state+1013904223;return state>>7; };
    for (U i=0;i<count;++i) {
        Host host;
        for (U s=0;s<16;++s) {
            if (s%3==0) host.Source(s==0 ? i&255 : next()&255);
            U dst=1+(s&1);
            U src=s<4 ? 0 : s<6 ? dst : next()%3;
            host.Copy(dst,src);
            host.Trace();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace ordergroups

#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
namespace windowpaint {
using U=std::uint32_t;
inline U trial,freed;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"paint event %u line %d\n",trial,line);std::abort(); }
}
inline U Type() { return 0x2590+trial%129; }
inline U Id() { return trial*0xd45b4a5u; }
inline U Stamp() { return 0u-trial*317; }
inline U Owners() { return trial%3; }
inline void Show(bool hasReference,bool object,U type,U stamp,U id,bool callback,bool first,bool second) {
    std::printf(" %u%u:%x:%x:%x:%u%u%u",unsigned(hasReference),unsigned(object),type,stamp,
                id,unsigned(callback),unsigned(first),unsigned(second));
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<count;++trial) {
        freed=0;
        std::printf("%u",trial);
        T::Test();
        Check(freed==U(Owners()==1));
        std::printf(" %u\n",freed);
    }
    return 0;
}
} // namespace windowpaint

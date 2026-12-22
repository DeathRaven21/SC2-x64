#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace camref {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"camera fixture line %d\n",line);std::abort(); }
}

template<class Host> int Run(int argc,char** argv) {
    const int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Host host(i%2?"WorldCamera":"LongSecondaryCameraName");
        std::printf("%d ",i);
        host.Inspect(i%2?"WorldCamera":"LongSecondaryCameraName");
        host.Wait(1+i%7,i%3==0);
        host.Record();
        host.Signal();
        host.Record();
        host.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace camref

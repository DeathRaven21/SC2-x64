#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace rulerefs {
using U=std::uint32_t;
inline void Verify(bool condition,int line=__builtin_LINE()) {
    if (!condition) {
        std::fprintf(stderr,"rules reference mismatch line %d\n",line);
        std::abort();
    }
}
template<class Driver> int Run(unsigned n,const char* name) {
    auto* file=std::fopen(name,"w+b");
    if (!file) return 2;
    for (U i=0;i<n;++i) {
        Driver session;
        session.CheckRefs(i);
        std::rewind(file);
        session.Write(file,i);
        long length=std::ftell(file);
        Verify(length>0);
        std::rewind(file);
        for (long j=0;j<length;++j) std::printf("%02x",std::fgetc(file));
        std::rewind(file);
        session.Read(file,i);
        std::putchar('\n');
    }
    std::fclose(file);
    std::remove(name);
    return 0;
}
} // namespace rulerefs

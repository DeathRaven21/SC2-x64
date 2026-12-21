#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace entityser {
using U=std::uint32_t;
inline U current=0;
inline void Check(bool b) { if (!b) { std::fprintf(stderr,"entity archive case %u\n",current);std::abort(); } }
inline float Scalar(U i) { return float(int(i*59%1021)-501)*0.125f; }
inline std::string Name(U i) { return std::string((i*17)%39,'a'+i%26); }
template<class Driver> int Run(U count) {
    Driver test;
    FILE* f=std::tmpfile();
    Check(f!=nullptr);
    static const char hex[]="0123456789abcdef";
    for (U i=0;i<count;++i) {
        current=i;
        std::rewind(f);
        test.Save(f,i);
        long size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for (long j=0;j<size;++j) {
            int c=std::getc(f);
            Check(c>=0);
            std::putchar(hex[c>>4]);
            std::putchar(hex[c&15]);
        }
        std::putchar('\n');
        std::rewind(f);
        test.Load(f,i);
        Check(std::ftell(f)==size);
    }
    std::fclose(f);
    return 0;
}
} // namespace entityser

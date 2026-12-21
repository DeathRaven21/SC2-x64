#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace simarmy {
using U=std::uint32_t;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline std::string Name(U index) { return std::string(index%27+1,char('a'+index%26)); }

template<class Driver> int Cases(U count,const char* path) {
    Driver::Register();
    FILE* f=std::fopen(path,"w+b");
    Require(f);
    for (U i=0;i<count;++i) {
        Driver d;
        std::rewind(f);
        d.Write(f,i);
        const auto size=std::ftell(f);
        Require(size>100);
        std::rewind(f);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(f));
        std::rewind(f);
        d.Read(f,i);
        Require(std::ftell(f)==size);
        std::putchar('\n');
    }
    std::fclose(f);
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace simarmy

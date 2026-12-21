#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

namespace economy {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Driver>
int Cases(unsigned count,const char* path) {
    Driver::Init();
    U seed=0x624010;
    for (U i=0;i<count;++i) {
        Driver src{},dst{};
        for (U j=0;j<21;++j) {
            seed=1664525*seed+1013904223;
            // Include both signs of signaling and quiet NaNs. Keep arbitrary 64-bit counters.
            U bits=seed;
            if (i<4) bits=(i==0 ? 0 : i==1 ? 0x80000000 : i==2 ? j+1 : 0xff7fffff);
            if (i>=4 && i<8) bits=0x7f800001u|(i&1?0x80000000u:0)|(i&2?0x400000u:0)|j;
            std::memcpy(reinterpret_cast<char*>(&src.totals)+4*j,&bits,4);
        }
        src.resource=decltype(src.resource)(i<3?i:seed);
        FILE* file=std::fopen(path,"w+b");
        Check(file);
        src.Write(file);
        long size=std::ftell(file);
        Check(size>=88);
        std::rewind(file);
        for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
        std::rewind(file);
        dst.Read(file);
        // 0x6239f0 passes each float through FLD/FSTP before WriteFloat.
        for (U j=6;j<21;++j) {
            auto* word=reinterpret_cast<char*>(&src.totals)+4*j;
            U bits;
            std::memcpy(&bits,word,4);
            if ((bits&0x7fffffffu)>0x7f800000u) bits|=0x400000;
            std::memcpy(word,&bits,4);
        }
        Check(std::ftell(file)==size && src.resource==dst.resource && !std::memcmp(&src.totals,&dst.totals,84));
        std::fclose(file);
        std::putchar('\n');
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace economy

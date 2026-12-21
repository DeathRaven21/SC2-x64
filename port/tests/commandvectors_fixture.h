#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace commandvectors {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Value(U i,U j) { return i*0x91af5d03u+j*0x08ac7605u; }
inline void Begin(U n,U cap,bool inlined) { std::printf("[%u %u %d]",n,cap,inlined); }
inline void Show(U bits) { std::printf(" %08x",bits); }

template<class Driver>
int Cases(unsigned count,const char* path) {
    Driver::Init();
    for (U i=0;i<count;++i) {
        Driver d;
        d.Build(i);
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        d.Save(f);
        long size=std::ftell(f);
        Check(size>50);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        d.Load(f);
        Check(std::ftell(f)==size);
        std::fclose(f);
        std::putchar('\n');
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace commandvectors

#pragma once
#include "float_fixture.h"

namespace projattrs {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool value) { if (!value) std::abort(); }

template<class T> int Cases(int argc,char** argv,const char* path) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random rng{0x789470};
    T test;
    for (U i=0;i<n;++i) {
        U bits[8];
        for (auto& b:bits) b=rng.Next();
        constexpr U edge[]{0x80000000,0x7f800000,0xff800000,0xffc12345,0x7f804321,0,0xbf800000,1};
        if (i%3==1) bits[i%4]=edge[(i/4)%8];
        test.Set(bits,i,rng.Next());
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        test.Save(f,i);
        long size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::putchar(' ');
        std::rewind(f);
        test.Load(f,i);
        Check(std::ftell(f)==size);
        std::fclose(f);
        std::putchar('\n');
    }
    std::remove(path);
    return 0;
}
} // namespace projattrs

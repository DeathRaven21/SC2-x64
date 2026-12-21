#pragma once
#include "float_fixture.h"
#include <string>

namespace weaponattrs {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Data {
    U i;
    float f[19];
    std::string damage;
    Data(U index,floats::Random& rng):i(index),damage(index%8 ? (index%2 ? "Nuclear":"Explosive damage override"):"") {
        for (auto& x:f) x=i%11 ? rng.Value():rng.Finite();
    }
};

template<class T> int Cases(int argc,char** argv,const char* path) {
    T::Setup();
    floats::Random rng{0x7dc0e0};
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        T driver;
        Data d(i,rng);
        driver.Populate(d);
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        driver.Save(f,i);
        auto size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::putchar(' ');
        std::rewind(f);
        driver.Load(f,i);
        Check(std::ftell(f)==size);
        std::fclose(f);
        std::puts("");
    }
    std::remove(path);
    T::Done();
    return 0;
}
} // namespace weaponattrs

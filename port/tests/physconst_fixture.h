#pragma once
#include "float_fixture.h"

namespace physconst {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Data {
    U i;
    float params[5];
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver::Setup();
    floats::Random rng{0x788910};
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    auto* f=std::tmpfile();
    Check(f);
    for (U i=0;i<n;++i) {
        Data d{i,{}};
        for (float& v:d.params) v=i%3 ? rng.Value():rng.Finite();
        std::rewind(f);
        Driver::Save(f,d);
        long size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(f));
        std::putchar(' ');
        std::rewind(f);
        Driver::Load(f,i);
        Check(std::ftell(f)==size);
        std::putchar('\n');
    }
    std::fclose(f);
    Driver::Done();
    return 0;
}
} // namespace physconst

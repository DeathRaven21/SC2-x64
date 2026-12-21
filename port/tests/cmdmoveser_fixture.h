#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"

namespace cmdmoveser {
using anires::Check;
using anires::U;
inline float Radius(U n) { return n%17==0 ? floats::FromBits(0x7f812345) : float(n)*.125f; }
inline float X(U n) { return float(int(n)-1024)*.25f; }
inline float Y(U n) { return float(3*n)*.125f; }
template<class Driver> int Cases(int argc,char** argv,const char* path) {
    U rounds=argc>1?U(std::atoi(argv[1])):512;
    Driver::Init();
    {
        Driver d;
        for (U n=0;n<rounds;++n) {
            anires::sequence=n;
            FILE* file=std::fopen(path,"w+b");
            Check(file);
            d.Save(file,n);
            std::rewind(file);
            for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
            std::rewind(file);
            d.Load(file,n);
            Check(std::fgetc(file)==EOF);
            std::fclose(file);
            std::puts("");
        }
    }
    Check(!std::remove(path));
    Driver::Finish();
    return 0;
}
} // namespace cmdmoveser

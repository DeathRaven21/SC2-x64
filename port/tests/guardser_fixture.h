#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"

namespace guardser {
using anires::Check;
using anires::U;
inline float X(U n) { return float(int(n)-1024)*.25f; }
inline float Y(U n) { return float(3*n)*.125f; }
inline U Cell(U n,U i) { return i==8 ? 1u<<(n%4) : (n*59+i*73)%1901-657; }
inline U Kind(U n) { return n&1; }
inline U Mode(U n) { return (n/2)%5; }
inline U Pattern(U n) { return (n*40503u+31u)^(n>>1); }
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
} // namespace guardser

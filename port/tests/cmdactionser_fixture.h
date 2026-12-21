#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"

namespace cmdactionser {
using anires::Check;
using anires::U;
inline U Kind(U n) { return n%3; }
inline U Mode(U n) { return (n/3)%3; }
inline int Silo(U n) { return int(n%7)-2; }
inline float X(U n) { return float(int(n)-1024)*.25f; }
template<class Driver> int Cases(int argc,char** argv,const char* path) {
    U rounds=argc>1?U(std::atoi(argv[1])):768;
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
} // namespace cmdactionser

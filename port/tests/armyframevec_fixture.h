#pragma once
#include "armyvariable_fixture.h"
#include <initializer_list>

namespace armyframevec {
using namespace armyvariable;
inline void Show(U x) { std::printf("%x ",x); }
inline void Name(const char* s) { std::printf("'%s' ",s); }

template<class Driver> int Run(int argc,char** argv) {
    const U cases=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<cases;++i) {
        Sample s(i);
        Driver d(s);
        U n=3+i%8;
        d.Resize(n);
        d.Assign(i%n);
        d.Trace();
        d.Erase(1,n-1);
        d.Insert(0,1,1);
        d.Insert(3,2,~0u);
        d.Trace();
        d.Insert(1,i%4,4);
        d.Resize(8+i%4);
        d.Assign(3);
        d.Insert(5,4,3);
        d.Trace();
        d.Erase(2,7);
        d.Resize(i%6);
        d.Trace();
        std::putchar('\n');
    }
    Driver::Limits();
    return 0;
}
} // namespace armyframevec

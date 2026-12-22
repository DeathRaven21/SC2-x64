#pragma once
#include "navregistry_fixture.h"

namespace navtables {
using navregistry::U;
using navregistry::types;
using navregistry::limit;
using navregistry::Trial;
using navregistry::Check;
using navregistry::Out;

template<class T> int Run(int argc,char** argv) {
    U cases=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<cases;++i) {
        Trial d(i);
        std::printf("%u ",i);
        T t;
        t.Table(d);
        t.Buffer(d,false);
        t.Buffer(d,true);
        std::putchar('\n');
    }
    T::Limits();
    return 0;
}
} // namespace navtables

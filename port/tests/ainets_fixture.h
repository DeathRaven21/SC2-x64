#pragma once
#include "neural_fixture.h"
#include <string>

namespace neural {
constexpr const char* names[]{"Bee","Alpha","Test","Test2","a","bee","middle","Unit",
                            "unit","","123456789012345","12345678901234567890","Net-03","Net-04"};

template<class Fixture> int TestBrain(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    Fixture f;
    floats::Random rng{0x62f940};
    for (U i=0;i<n;++i) {
        auto* key=names[rng.Next()%(sizeof(names)/sizeof(names[0]))];
        bool remove=i%5==3;
        U nIn=1+rng.Next()%5,nHidden=2+rng.Next()%7,nOut=1+rng.Next()%3;
        f.Change(key,nIn,nHidden,nOut,remove);
        f.State();
        std::puts("");
    }
    return 0;
}
} // namespace neural

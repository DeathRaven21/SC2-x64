#pragma once
#include "scenemovie_fixture.h"

namespace frontlayer {
using scenemovie::Check;
using scenemovie::U;
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        {
            Probe host(i);
            Check(!host.Active());
            host.SetActive(i&1);
            host.NoAction(i);
            std::printf(" %d",host.Active());
            for (bool value:{true,bool(i&16),false}) {
                host.Pause(value);
                host.ShowRings(value);
            }
            host.SetActive(!(i&1));
            std::printf(" %d",host.Active());
        }
        std::puts("");
    }
    return 0;
}
} // namespace frontlayer

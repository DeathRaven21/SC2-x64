#pragma once
#include "asyncnetwork_fixture.h"

namespace boardworker {
using asyncnetwork::U;
using asyncnetwork::Check;
inline void State(U status,bool running,bool complete,bool active) {
    std::printf(" %u:%d%d%d",status,running,complete,active);
}
template<class Probe> int Run(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        {
            Probe p;
            p.Show();
            for (int j=0;j<3;++j) {
                auto pattern=(i>>(3*j))&7;
                p.Reset();p.Show();
                if (pattern==7) continue;
                p.Start();p.Show();
                if (pattern==6 && j==2) break;
                if (pattern&1) p.Pump();
                else if (pattern&2) p.Wait();
                else if (pattern&4) p.Stop();
                else p.Reset();
                p.Show();
                if (pattern&1) p.Stop();
                p.Show();
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace boardworker
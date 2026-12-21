#pragma once
#include "float_fixture.h"
#include "aniresource_fixture.h"
namespace cleanup {
using anires::Check;
using anires::U;
using floats::Bits;
inline void Show(U v) { std::printf("%x ",v); }
enum Field { Attacker,Transport,Navigator,Builder,Silo,Dispatch,Alternate,Immediate,
             Queue,Extra,Instant,Agent,FieldCount };
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):16384;
    for (U i=0;i<n;++i) {
        U mask=(i/4)^4095;
        Show(i);
        Driver d(mask,i&1);
        d.Trace();
        if (i&2) { d.Stop();d.Trace(); }
        d.Cleanup();d.Trace();
        d.Cleanup();d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace cleanup

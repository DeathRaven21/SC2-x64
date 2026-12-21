#pragma once
#include "float_fixture.h"

namespace econevent {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool v) { if (!v) std::abort(); }
inline void Show(U v) { std::printf("%x,",v); }
constexpr char script[]=R"(
unit={}
log=''
function progress(owner,fraction)
    if unit~=owner then log=log.."?" end
    log=log.."["..fraction.."]"
end
)";
struct Trial {
    U mode;
    float energy,mass,seconds;
    explicit Trial(U i) {
        floats::Random r{0x8a6ad0+i*73};
        mode=i%3;
        energy=i%6 ? float(r.Next()%400)*.125f:0;
        mass=i%5 ? float(r.Next()%80)*.375f:0;
        seconds=float(r.Next()%78)*.0125f;
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial t(i);
        std::printf("%u ",i);
        Driver world(t);
        world.State();
        for (U j=0;j<14;++j) {
            if (!(i%7) && j==4) break;
            world.Tick((i+j)%5);
            world.State();
        }
        world.Drop();
        std::puts("");
    }
    return 0;
}
} // namespace econevent

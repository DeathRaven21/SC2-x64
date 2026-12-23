#include "userglobals_fixture.h"
#include <system_error>
#include <limits>
#include <cstring>

namespace userglobals {
struct Native {
    void Categories() {
        auto& system=std::system_category();
        auto& generic=std::generic_category();
        for (U i=0;i<CategoryCount;++i) {
            for (auto* category:{&system,&generic,&generic,&generic,&system})
                std::putchar(*category==system?'S':'G');
            std::puts("");
        }
    }
    static U Bits(float f) {
        U result;
        std::memcpy(&result,&f,sizeof result);
        return result;
    }
    void ExtraNaNs() {
        if (Bits(std::numeric_limits<float>::quiet_NaN())!=0x7fc00000 ||
            Bits(std::numeric_limits<float>::infinity())!=0x7f800000 ||
            Bits(-std::numeric_limits<float>::infinity())!=0xff800000) std::abort();
    }
    U Sign(U,U seed) const {
        return seed^Bits(-0.f);
    }
    // Unused per-file globals retain only the default discriminator byte.
    U Initialize(U,U index,U initial) const { return index ? initial&0xff000000u : 0u; }
};
} // namespace userglobals

int main(int argc,char** argv) { return userglobals::Run<userglobals::Native>(argc,argv); }

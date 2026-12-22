#include "userglobals_fixture.h"
#include <system_error>

namespace userglobals {
struct Native {
    void Categories() {
        auto& system=std::system_category();
        auto& generic=std::generic_category();
        for (auto* category:{&system,&generic,&generic,&generic,&system})
            std::putchar(*category==system?'S':'G');
        std::puts("");
    }
    // Unused per-file globals retain only the default discriminator byte.
    U Initialize(U,U index,U initial) const { return index ? initial&0xff000000u : 0u; }
};
} // namespace userglobals

int main(int argc,char** argv) { return userglobals::Run<userglobals::Native>(argc,argv); }

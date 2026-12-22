#include "econvars_fixture.h"
#include "Console.h"
#include "EconomyOverlaySettings.h"

namespace econvars {
using namespace Moho;
struct Native {
    void Describe(const char* name) {
        auto* variable=Console::Get().Find(name);
        Check(variable!=nullptr);
        std::printf("%s [%s]\n",variable->Name(),variable->Help());
    }
    void Values() {
        using S=Moho::draw::EconomyOverlaySettings;
        std::printf("%u %u %d",U(S::hide),U(S::floating),S::point);
        for (float value:{S::duration,S::velocity,S::mass.x,S::mass.y,S::mass.z,
                          S::energy.x,S::energy.y,S::energy.z})
            std::printf(" %08x",floats::Bits(value));
        std::puts("");
    }
    void Set(const char* text) { Console::Get().Execute(text); }
};
} // namespace econvars

int main(int argc,char** argv) { return econvars::Run<econvars::Native>(argc,argv); }

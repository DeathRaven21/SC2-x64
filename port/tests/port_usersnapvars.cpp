#include "usersnapvars_fixture.h"
#include "Console.h"
#include "UIBuildDragger.h"
#include "UserWorldSettings.h"

namespace usersnapvars {
using namespace Moho;
struct Native {
    void Describe(const char* name) {
        auto* variable=Console::Get().Find(name);
        Check(variable!=nullptr);
        std::printf("%s [%s]\n",variable->Name(),variable->Help());
    }
    void Values() {
        std::printf("%08x %d %08x %08x\n",floats::Bits(UserWorldSettings::syncTerrainLOD),
                    UserWorldSettings::teamColorLookupCount,floats::Bits(UIBuildDragger::mSearchRadius),
                    floats::Bits(UIBuildDragger::mSnapFactor));
    }
    void Set(const char* text) { Console::Get().Execute(text); }
};
} // namespace usersnapvars

int main(int argc,char** argv) { return usersnapvars::Run<usersnapvars::Native>(argc,argv); }

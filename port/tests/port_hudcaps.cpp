#include "hudcaps_fixture.h"
#include "../src/moho/HudCommandNames.h"

namespace hudcaps {
struct Native {
    static U Cap(const std::string& name) { return U(Moho::ui::HudCommandCap(name)); }
    static std::vector<std::string> Names(U bits) { return Moho::ui::HudCommandNames(bits); }
};
} // namespace hudcaps

int main(int argc,char** argv) {
    return hudcaps::Compare<hudcaps::Native>(argc,argv);
}

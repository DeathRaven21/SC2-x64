#include "orig32.h"
#include "../aispeed_fixture.h"

namespace aispeed {
struct Original {
    U unit[0x76c/4]{},navigator[0x64/4]{},agent[0x70/4]{};
    void Init(bool air,bool attached,U status,State before) {
        navigator[0]=air ? 0x13659d4:0x136593c;
        navigator[0x58/4]=P(unit);
        navigator[0x60/4]=status;
        unit[0x768/4]=attached ? P(agent):0;
        agent[0x50/4]=before.value50;
        agent[0x54/4]=0x54321000|before.flags;
        agent[0x6c/4]=before.value6c;
    }
    U Slot(unsigned offset) const { return *reinterpret_cast<U*>(navigator[0]+offset); }
    U Through() const { return Call(Slot(0x2c),{0,P(navigator)})&255; }
    U Status() const { return Call(Slot(0x3c),{0,P(navigator)}); }
    void Set(bool value) { Call(Slot(0x28),{0,P(navigator)},{U(value)}); }
    State Values() const {
        if ((agent[0x54/4]>>8)!=0x543210) std::abort();
        return {agent[0x54/4]&255,agent[0x50/4],agent[0x6c/4]};
    }
};
} // namespace aispeed

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return aispeed::Run<aispeed::Original>(argc,argv);
}

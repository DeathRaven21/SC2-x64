#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace hudattack {
using U=std::uint32_t;
struct Frame {
    U count,flags;
    bool wasActive,present;
    bool Launcher(U i) const { return (flags>>(2*i))&1; }
    bool Other(U i) const { return (flags>>(2*i+1))&1; }
};
constexpr auto bitmap="alternate_cannon";
template<class Player> int Run(int n) {
    Player player;
    for (int i=0;i<n;++i) {
        Frame frame{U(i%5),U((i/5)&255),bool((i/1280)&1),true};
        // On restoration the packed PC scene always has the attack button.
        if (!frame.wasActive && i%13==4) frame.present=false;
        player.Select(frame);
        std::printf("%d %u",i,U(player.Active()));
        for (U j=0;j<4;++j) std::printf(" %s",player.Path(j).c_str());
        std::puts("");
    }
    return 0;
}
} // namespace hudattack

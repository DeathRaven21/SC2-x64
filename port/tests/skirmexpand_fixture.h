#pragma once
#include "skirmclear_fixture.h"
#include <string>

namespace expansion {
struct Plan : Trial {
    U Seed() const { return i*637337+71; }
    U Count() const { return i*5%23; }
    U Tick() const { return i%11 ? 99:0; }
    bool NoRush() const { return i%9==1; }
    bool Water() const { return i%2!=0; }
    bool Blocked(U mode) const { return (i+mode)%4==0 || (i+mode)%5==3; }
    bool Pool() const { return i%7!=0; }
    bool Transport() const { return (i/3)%3!=0; }
    bool Unfinished() const { return i%8==5; }
    Point Target() const { return i%4==1 ? peers[0]:i%4==2 ? previous:Point{}; }
    bool Enabled(U step) const { return step>=4 || (i+step)%5!=1; }
};
constexpr const char* labels[]{"Land","Naval","Reserve"};
template<class Driver>
int ExpandCases(int argc,char** argv) {
    U count=argc>1 ? std::atoi(argv[1]):128;
    for (U i=0;i<count;++i) {
        Plan t{{i}};
        Driver game{t};
        if (i%16) {
            game.Mark(7,{96,1,96});
            game.Mark(0,{130,2,88});
            game.Mark(0,{148,3,184});
            game.Mark(7,{174,4,83});
            for (auto p:peers) game.Mark(0,p);
        }
        game.Start();
        game.ShowState();
        // Simultaneous requests must queue only one copy of an army.
        for (auto army:{1u,0u,1u,2u,2u}) Value(game.Request(army));
        game.Start();
        for (U step=0;step<6;++step) {
            game.Process(t.Tick()+step,t.Enabled(step),step);
            game.Process(t.Tick()+step,t.Enabled(step),step);
            game.ShowState();
        }
        game.ShowBases();
        std::puts("");
    }
    return 0;
}
} // namespace expansion

#pragma once
#include "mainmenu_fixture.h"

namespace menushortcuts {
using mainmenu::Check;
using mainmenu::U;
using mainmenu::Service;
enum Item { Lock,LockMark,Private,PrivateMark,Wheel,Count };
constexpr const char* names[]{"host_2_checkbox","host_2_check","host_4_checkbox","host_4_check","rs_menu_wheel"};
struct Trial {
    U i;
    bool Flag(U n) const { return ((i*2654435769u)>>n)&1; }
    bool Controller() const { return i&1; }
    int Faction() const { return int((i/2)%7)-2; }
    int Mode() const { return int((i/14)%6)-2; }
    const char* Argument() const { return Flag(12)?"exit command argument for this test":""; }
};
inline Trial trial{};
inline void Toggle(bool privacy,bool checked,U event) {
    Check(event==(checked?21u:23u));
    Service(privacy?"private":"key",checked);
}
inline void MainState(bool menu,bool active,bool visible,bool navigation,bool pending,bool callback) {
    std::printf(" %d%d%d%d%d%d",menu,active,visible,navigation,pending,callback);
}
inline void Hosting(bool menu,bool active,bool locked,bool lockMark,bool privacy,bool privacyMark) {
    std::printf(" %d%d%d%d%d%d",menu,active,locked,lockMark,privacy,privacyMark);
}
inline void Exit() { std::printf(" exit"); }
inline void Credits() { std::printf(" credits"); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T probe;
        probe.Start();
        probe.Transition();
        probe.Dump();
        probe.Key();
        probe.Dump();
        probe.Privacy();
        probe.Dump();
        if (trial.Flag(11)) {
            probe.Privacy();
            probe.Dump();
        }
        std::printf("\n");
    }
    return 0;
}
} // namespace menushortcuts

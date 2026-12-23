#pragma once
#include "userlist_fixture.h"
#include <string>

namespace userlist {
constexpr const char* cycleScript="assert(UISetNextSelectionFireMode(1,false)==nil)";
constexpr const char* cycleHelp=
    "SetNextSelectionFireMode - Called on key bound request to cycle through fire mode on selected units.";
struct FireCase {
    U i;
    U Action() const { return i%3; } // icon, set, cycle
    U Count() const { return (i/3)%4; }
    U Mode() const { return (i/12)%3; }
    U Caps(U j) const { return ((i/36)>>(j%3))&1 ? 0x21 : 0x01; }
    bool Dead(U j) const { return ((i/288)>>j)&1; }
    int State(U j) const {
        if ((i/2304)%2) return int(((i/12)+j*(i/36))%5)-1;
        return int((i/12+j*((i/72)%3))%3);
    }
    bool ViaLua() const { return (i/36+i/4608)%2!=0; }
    bool NoView() const { return Action()==2 && i%37==0; }
    void Report(bool visible,const std::string& up,const std::string& down,
                const std::string& over,const std::string& disabled) const {
        std::printf("%u %s %s %s %s",unsigned(visible),up.c_str(),down.c_str(),
                    over.c_str(),disabled.c_str());
    }
};
} // namespace userlist

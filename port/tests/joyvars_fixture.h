#pragma once
#include "float_fixture.h"
#include <string>

namespace joyvars {
template<class Host> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    Host host;
    for (auto name:{"joy_useJoystickInput","dbg_disableJoystickIdleBeats",
                    "joy_doubleclickwindow","joy_heldbuttonwindow"}) host.Describe(name);
    host.Report();
    floats::Random r{0x1086a10};
    for (int i=0;i<count;++i) {
        host.Execute(i&1?"joy_useJoystickInput off":"joy_useJoystickInput true");
        host.Execute(i%3?"dbg_disableJoystickIdleBeats 0":"dbg_disableJoystickIdleBeats = 1");
        std::string a="joy_doubleclickwindow = "+std::to_string(int(r.Next()%1051)-50)+".8125";
        std::string b="joy_heldbuttonwindow = "+std::to_string(r.Next()%850)+".0625";
        host.Execute(a.c_str());
        host.Execute(b.c_str());
        if (i%5==0) host.Execute("joy_doubleclickwindow *= 1.75");
        if (i%7==0) host.Execute("joy_heldbuttonwindow -= 9.3125");
        host.Report();
    }
    return 0;
}
inline void Values(bool use,bool noIdle,float dbl,float held) {
    std::printf("%d %d %08x %08x\n",int(use),int(noIdle),floats::Bits(dbl),floats::Bits(held));
}
} // namespace joyvars

#pragma once
#include "gsmplayer_fixture.h"

namespace gsmlobby {
using anires::U;
using anires::Check;
inline bool profile=false;
inline std::string name;
inline void State(bool steam,bool lan,const std::string& display,bool ready) {
    std::printf(" |%u%u%u=%s",steam,lan,ready,display.c_str());
}

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        profile=(i&1)!=0;
        name=std::string(gsmplayer::Bits(i,11)%41,'a'+i%26);
        {
            Host host;
            host.Show();
            for (U j=0;j<7;++j) {
                auto bits=gsmplayer::Bits(i,j+1);
                profile=(bits&0x100)!=0;
                switch ((bits>>12)%6) {
                case 0: host.StartSteam(); break;
                case 1: host.StartLAN(); break;
                case 2: host.ReleaseSteam(); break;
                case 3: host.ReleaseLAN(); break;
                case 4: host.StartSteam(); host.StartLAN(); break;
                case 5: host.ReleaseLAN(); host.ReleaseSteam(); break;
                }
                host.Show();
            }
            host.Invite(i);
        }
        std::puts("");
    }
    return 0;
}
} // namespace gsmlobby

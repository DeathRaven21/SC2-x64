#pragma once
#include "researchpanel_fixture.h"

namespace researchactions {
using namespace researchpanel;

inline void Sound(const char* cue) { std::printf("[%s] ",cue); }

template<class Client> int Execute(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Plan plan(i);
        Client client(plan);
        Show(i);
        client.State();
        client.Gates(false,false,false);
        client.Tab();
        client.Gates(true,true,false);
        client.Hud(1);
        client.Gates(true,false,true);
        client.Tab();
        client.Gates(true,false,false);
        client.Run("assert(UIResearchLockHidden(true) == true)");
        client.Hud(1);
        client.Run("assert(UIResearchLockHidden(false) == false)");
        client.Hud(0);
        client.Hud(2);
        client.Hud(1);
        client.Close(0);
        client.Tab();
        client.Lock(true);
        client.Tab();
        client.Lock(false);
        client.Tab();
        client.Cells();
        client.Buy(0,0);
        client.Buy(2,1);
        for (U k:{2u,1u,0u,1u,2u}) {
            client.Buy(1,k);
            client.Cells();
        }
        client.Read();
        client.Close(1);
        client.Tab();
        client.Hud(1);
        std::putchar('\n');
    }
    return 0;
}
} // namespace researchactions

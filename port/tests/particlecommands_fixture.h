#pragma once
#include "float_fixture.h"

namespace particlecommands {

inline int Run(int count) {
    Status();
    const char* commands[]{"ren_Beams on","ren_beams off","REN_BEAMS tog","ren_Beams = 0",
                           "ren_Beams 1","ren_Beams = -5","ren_Beams = 2"};
    const char* ops[]{"","= ","+= ","-= ","*= ","/= "};
    floats::Random r{0x10653d0};
    for (int i=0;i<count;++i) {
        Execute(commands[r.Next()%7]);
        char command[80];
        auto op=ops[r.Next()%6];
        auto value=int(r.Next()%40001)-20000;
        std::snprintf(command,sizeof(command),"efx_ParticleWaterSurface %s%d.%03u",op,value,r.Next()%1000);
        Execute(command);
        Status();
    }
    return 0;
}
} // namespace particlecommands

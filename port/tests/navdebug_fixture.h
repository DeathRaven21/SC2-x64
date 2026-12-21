#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>

namespace navdebug {
using U=std::uint32_t;
inline void Out(U value) { std::printf("%x,",value); }
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
inline void Output(U,const char* message) { std::printf("[%s]",message); }

constexpr const char* commands[]={
    "gpnav_LogRequests","gpnav_SlotCushion","gpnav_SlotGridSize","gpnav_Dynamic",
    "gpnav_PathMerging","gpnav_DumpAgentCostField","gpnav_DumpAgentPathUsage","gpnav_DumpPathMemUsage"
};
constexpr const char* values[]={""," 0"," 0.25"," 1.375"," -2", " invalid", " 2.5", " 1.5 extra",
    " 0.75"," .125"," 3.125tail"," 1.20000000000000001", " 1e-1"," 3"," 0.375"," 1"};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Driver d;
        auto run=[&](U id,const char* arg="") {
            char command[100];
            std::snprintf(command,sizeof(command),"%s%s",commands[id],arg);
            d.Run(command);
        };
        run(5);run(5," 1");run(6);run(7);
        run(0);run(1);run(2);
        d.Prepare(i);
        d.Settings();
        run(1,values[i%16]);d.Settings();
        run(2,values[(i/16+i)%16]);d.Settings();
        d.Join(i);
        d.Layout();
        run(2," 0.75");d.Settings();
        d.Layout();
        run(3);run(4);d.Settings();
        run(3," 0");run(4," 0");run(0);d.Settings();
        for (U mode=0;mode<5;++mode) {
            d.Select(mode,i);
            run(5);run(5," all");run(6);run(7);
            d.Inspect();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace navdebug
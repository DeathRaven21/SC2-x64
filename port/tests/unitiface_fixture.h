#pragma once
#include "float_fixture.h"

namespace unitiface {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U value) { std::printf("%x ",value); }
enum Lookup { Find,Create,Float,String };

template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):1024;
    floats::Random rng{0x7945c0};
    Driver d;
    for (U i=0;i<count;++i) {
        std::printf("%u ",i);
        d.Setup(i%4,i&4,i&8);
        d.Probe();
        const char* paths[]{"Health","Damage_Total","Damage_Mass","SCORE","score","Timer_Seconds"};
        for (U j=0;j<20;++j) {
            auto path=paths[rng.Next()%6];
            bool user=rng.Next()&1;
            d.Stat(user,Find,path);
            d.Stat(user,Lookup(1+rng.Next()%3),path);
            d.Stat(user,Find,path);
            d.Stat(!user,Find,path);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitiface

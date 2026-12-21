#pragma once
#include "float_fixture.h"

namespace dbgtoggle {
using U=std::uint32_t;
inline void Check(bool ok,unsigned line=__builtin_LINE(),const char* file=__builtin_FILE()) {
    if (!ok) {
        std::fprintf(stderr,"%s:%u\n",file,line);
        std::abort();
    }
}
template<class T> int Run(int argc,char** argv) {
    T driver;
    const char* lines[]{
        "dbg","dbg G","dbg gp","DBG gr","dbg CoL","dbg Ra","dbg WEAPONS",
        "dbg w","dbg r","dbg COLLISION","dbg Grid","dbg GpNav","dbg missing",
        "dbg grid invalid","dbg grid; dbg grid; dbg g","dbg r; dbg radar; dbg r",
        "dbg UnknownVeryLongOverlayName","dbg weapons; dbg collision; dbg gpnav",
        "dbg gRID; dbg gR; dbg gr","dbg Weapons; dbg w","dbg G; dbg gpna",
        "dbg w; dbg R; dbg c; dbg g; dbg gr","dbg g; dbg g; dbg G","dbg \"\""
    };
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        if (i%19==17) driver.Direct(false);
        else if (i%19==18) driver.Direct(true);
        else driver.Execute(lines[i%(sizeof(lines)/sizeof(*lines))],i%13!=10);
        driver.Show();
        std::puts("");
    }
    return 0;
}
} // namespace dbgtoggle

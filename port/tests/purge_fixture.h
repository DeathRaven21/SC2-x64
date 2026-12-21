#pragma once
#include "float_fixture.h"

namespace purge {
using U=std::uint32_t;
inline void Check(bool ok,unsigned line=__builtin_LINE(),const char* file=__builtin_FILE()) {
    if (!ok) {
        std::fprintf(stderr,"%s:%u\n",file,line);
        std::abort();
    }
}

constexpr U count=28;
inline U Prefix(U slot) {
    U n=(slot*17+3)%count;
    return ((n%7)<<28)|((n/7%3)<<20);
}

template<class T> int Run(int argc,char** argv) {
    T driver;
    const char* lines[]{
        "Purge","Purge noSuchType","Purge all","Purge unit","PURGE UNIT 1",
        "purge projectile 2","purge shielD","purge OTHER 0","purge Prop -1",
        "purge Projector 1","Purge enti 2","purge aLl 0","purge allx",
        "purge PrOpErTy nonsense","purge Unit 2 0 1","purge shiel 1",
        "purge entiTy;purge all","purge proj 0;purge other 1;purge ProJ",
        "purge unit 1stuff","purge Unit 99","purge otherStuff 2",
        "purge SHIELDLONGERTHANFIFTEEN 1","purge NotAnEntityTypeAtAll",
        "purge unit 256","purge prop 255","purge \"\"","purge ent"
    };
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        driver.Prepare(i%13!=9,i%11!=8);
        if (i%7==4) driver.Direct();
        driver.Execute(lines[i%(sizeof lines/sizeof *lines)]);
        driver.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace purge

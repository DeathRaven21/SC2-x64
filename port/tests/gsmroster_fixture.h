#pragma once
#include "gsmgame_fixture.h"
#include <type_traits>

namespace roster {
using gsmgame::Check;
using gsmgame::U;
using Byte=unsigned char;
struct Trial {
    U i;
    Byte Limit() const { return Byte(i%17==3?255:i%13); }
    U Count() const {
        if (i==8) return 255;
        if (i==9) return 260;
        return (i*19+7)%16;
    }
    Byte Slot(U j) const {
        if (i==8 || i==9 || i%5==0) return Byte(j);
        if (i%5==1) return Byte(j%2);
        if (i%5==2) return Byte(j*79+i);
        return Byte((i+j*7)%13);
    }
    U Id(U j) const { return 100000*i+j; }
    bool Observer(U j) const { return i>9 && (i+j*7)%5<2; }
    int Team(U j) const { return i%4==1 ? -1:int((i+j)%5)-1; }
    Byte Query(U j) const {
        if (j==0) return 255;
        if (j==1) return 0;
        return j%2 ? Byte(j):Slot(j%7);
    }
};
template<class F> void Difference(U i,F field) {
    U only=i%29;
    U f=0;
    gsmplayer::Fields(i,[&](U offset,auto value,auto member) {
        using T=decltype(value);
        if (only!=f++) return;
        if constexpr (std::is_same_v<T,std::string>) value+=std::string("\0x",2);
        else if constexpr (std::is_same_v<T,bool>) value=!value;
        else if constexpr (std::is_floating_point_v<T>) value+=15.f;
        else value=T(value^1);
        field(offset,value,member);
    });
}
template<class Client> int Run(int argc,char** argv) {
    Client host;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u ",i);
        host.Test(Trial{i});
        std::putchar('\n');
    }
    return 0;
}
} // namespace roster

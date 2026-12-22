#pragma once
#include "gsmgame_fixture.h"

namespace matchinbox {
using gsmplayer::U;
using gsmplayer::Bits;
using gsmplayer::Check;
constexpr U stride=0xa4;
struct Case {
    U i;
    U Size() const { return (i*7+i/5)%13; }
    U Player(U n) const { return i*17+n; }
    U Value() const { return Bits(i,37); }
    bool Special() const { return i%7==3; }
    U First() const { return Bits(i,41)%(Size()+1); }
    U Last() const { return First()+Bits(i,43)%(1+Size()-First()); }
};
inline void Row(U a,U b) { std::printf(" %08x,%08x",a,b); }
inline void Log(bool pending,U value,U size,U capacity) {
    std::printf(" %u:%08x %u/%u",unsigned(pending),value,size,capacity);
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe probe;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Case t{i};
        if (!(i%4)) probe.Dismiss();
        probe.Publish(t);
        if (i&1) probe.Dismiss();
        if (i%5==3) probe.Dismiss();
        std::puts("");
    }
    return 0;
}
} // namespace matchinbox
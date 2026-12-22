#pragma once
#include "gsmpeers_fixture.h"
#include <numeric>
#include <vector>

namespace scgamestarts {
using gsmpeertest::U;
using gsmpeertest::Byte;
using gsmpeertest::Check;

struct Trial {
    U i;
    U Count() const { return (i/7)%10; }
    U Spots() const { return i%79==0?255:(i/13)%11; }
    bool Attached() const { return i%6!=1; }
    bool Active() const { return i%5!=1; }
    bool Finalized() const { return i%13==1; }
    bool Human(U j) const { return !j || (j==3 && i%3==0); }
    Byte Slot(U j) const { return Byte((j*7+i)%11); }
    Byte Start(U j) const { return i&4?Byte(1):Byte(j+5); }
    const char* Spawn() const {
        const char* values[]={"fixed","random","RANDom with a suffix","randomized","Random","ran",""};
        return values[i%7];
    }
};
inline U randomState,draws;
inline U Draw() {
    ++draws;
    randomState=randomState*1664525+1013904223;
    return randomState;
}
inline void Player(Byte slot,U id,Byte start) {
    std::printf(" %u/%u=%u",U(slot),id,U(start));
}
inline void Finalize(bool ready) { std::printf(" finalize%u",U(ready)); }
inline void Report(bool ok,const char* reason) {
    std::string text=reason?reason:"";
    for (auto& c:text) if (c=='\n') c='|';
    std::printf(" can%u[%s]",U(ok),text.c_str());
}
template<class Test> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        draws=0;
        randomState=i;
        Trial t{i};
        Test view(t);
        std::printf("%u",i);
        view.CanLaunch();
        bool ok=view.Launch();
        std::printf(" launch%u draws%u",U(ok),draws);
        view.Dump();
        std::putchar('\n');
    }
    // The UI stores a byte count. Exercise the shared shuffle's second
    // 15-bit draw separately once a range exceeds 32767 elements.
    std::vector<int> values(32773);
    std::iota(values.begin(),values.end(),0);
    randomState=25;
    draws=0;
    Test::Shuffle(values);
    std::printf("draws %u",draws);
    for (int value:values) std::printf(" %d",value);
    std::putchar('\n');
    return 0;
}
} // namespace scgamestarts

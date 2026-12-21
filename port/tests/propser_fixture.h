#pragma once
#include "entityser_fixture.h"

namespace entityser {
struct Scene {
    U i;
    bool Database() const { return i%4==0; }
    U Count() const { return Database()?1+(i/4)%4:1; }
    U Id(U j) const { return 0x2ff00000u+j; }
    U Width() const { return 1+i%5; }
    U Height() const { return 1+(i/5)%4; }
    U Caps() const { return ((i/7)%3==0?0:3)|((i/7)%3==1?0:8); }
    bool Block() const { return (i/5)&1; }
    bool Destructible() const { return (i/7)&1; }
    bool Bounded(U j) const { return bool((i+2*j)%5); }
    bool Marked(U j) const { return (i+j)%7==0; }
    bool Killed(U j) const { return (i+j)%3==0; }
    int Priority(U j) const { return int((i*31+j*11)%13)-7; }
    int Tick(U j) const { return int(i*11+j*3); }
    float X(U j) const { return 4.f+7.f*j+(i%3)*.5f; }
    float Z() const { return 5.f+float(i%17); }
};
inline void Mask(const U* bits) {
    U hash=0;
    for (U j=0;j<32;++j) hash=(hash*257)^bits[j];
    std::printf("%x ",hash);
}
} // namespace entityser

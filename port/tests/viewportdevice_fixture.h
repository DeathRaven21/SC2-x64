#pragma once
#include "renviewport_fixture.h"

namespace renview {
inline U attempt,trial;
inline Size SizeOf(U i) {
    Check(i<2);
    return {int(513+((trial*37)%589)+311*i),int(369+((trial*41)%311)+127*i)};
}
inline Size MapSize() { return {int(17+trial%43),int(31+trial%47)}; }
inline bool Attached() { return trial%3!=0; }
inline bool DecalsEnabled() { return Attached() && (trial&16); }
inline bool UI() { return trial&8; }
inline U Samples(U head) { return trial&(2u<<head)?4:0; }
inline void FrameSize(U i,U w,U h) { std::printf(" F%u,%u,%u",i,w,h); }
inline void DisplaySize(U w,U h) { std::printf(" S%u,%u",w,h); }
inline void Bloom(U i) { std::printf(" B%u",i); }
inline void MeshReset(bool full) { std::printf(" M%d",full); }
inline void Targets(U i,U refraction,U depth,U linear,U temporary,U visibility) {
    std::printf(" T%u,%u,%u,%u,%u,%u",i,refraction,depth,linear,temporary,visibility);
}
inline U AllocateTarget(char kind,U w,U h,U format) {
    ++attempt;
    U id=(trial+attempt)%13?attempt:0;
    std::printf(" %c%u,%u,%u,%u",kind,w,h,format,id);
    return id;
}
template<class Driver> int DeviceCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        attempt=0;
        {
            Driver driver;
            driver.CreateDevice(!(trial%8));
            if (trial&32) driver.CreateDevice(false);
            driver.Lose(false);
            if (trial%5) driver.CreateDevice(false);
            driver.Lose(true);
            if (trial&64) driver.Lose(true);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace renview

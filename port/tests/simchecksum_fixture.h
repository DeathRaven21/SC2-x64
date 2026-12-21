#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace checksum {
using U=unsigned;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline U trial;
inline U Armies() { return (trial/2)%4; }
inline U Entities() { return (trial/8)%5; }
inline bool Trace() { return (trial&1)!=0; }
inline U Beat() {
    constexpr U values[]{0,1,99,100,101,200,0xffffffffu,300};
    return values[(trial/40)%8];
}
inline const char* Label(U i) { return i%2?"long player name with spaces":"abc"; }
inline const char* ArmyName(U i) { return i%2?"ARMY_2":"extremely-long-army"; }
inline const char* BlueprintName(U i) {
    return i%3==0?nullptr:i%3==1?"uel0001":"/units/uel0002/uel0002_unit.bp";
}
inline U Flags(U i,U j) { return (trial/2+3*i+7*j)*0x5bb2cf17u; }
inline U Id(U i) { return 0x80000001u+(3-i)*0x2000000u+trial/2; }
inline U Research(U i) { return (trial/6+i)%4; }
inline void Totals(void* data,U i) {
    unsigned long long storage[]{0,Flags(i,0),0xdee1123400000000ull+trial/2};
    std::memcpy(data,storage,24);
    float values[15];
    for (U j=0;j<15;++j) values[j]=float(int(Flags(i,j)%512)-245)*.125f;
    std::memcpy(static_cast<char*>(data)+24,values,60);
}
inline float Health(U i) { return i==3?-0.f:float((trial/2+i)%125)-3.5f; }
inline void Pose(void* data,U i) {
    float values[7];
    for (U j=0;j<7;++j) values[j]=float(int(Flags(i,j)%128)-90)*.0625f;
    std::memcpy(data,values,28);
}
inline void Velocity(void* data,U i) {
    float values[]{float(i)*.25f,-0.f,-float(Flags(i,2)%512)*.0625f};
    std::memcpy(data,values,12);
}
inline void Random(void* data) {
    U state[626];
    for (U j=0;j<624;++j) state[j]=Flags(7,j);
    state[624]=trial%624; // deliberately differs between trace and non-trace
    state[625]=0xc0400000;
    std::memcpy(data,state,sizeof state);
    static_cast<unsigned char*>(data)[0x9c8]=static_cast<unsigned char>((trial/2)%2);
}
inline void Show(const void* digest,const std::string& log) {
    std::printf("%u ",trial);
    for (U i=0;i<96;++i) std::printf("%02x",static_cast<const unsigned char*>(digest)[i]);
    std::printf(" %zu ",log.size());
    for (auto c:log) std::putchar(c=='\n'?'|':c);
    std::puts("");
}
} // namespace checksum

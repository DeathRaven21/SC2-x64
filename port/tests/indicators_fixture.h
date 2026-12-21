#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

namespace indicators {
using U=std::uint32_t;
inline U Bits(float v) {
    U raw;
    std::memcpy(&raw,&v,4);
    return raw;
}
struct Case {
    U n;
    bool Flag(unsigned index) const { return (n>>index)&1; }
    float Aspect(unsigned k) const { return (8+((n+7*k)%32))*.0625f; }
    float Distance(unsigned k) const { return (30+((n+5*k)%151))*.875f; }
    float Limit() const { return Flag(4)?333.f:-1.f; }
    float Fraction() const { return ((n*281u+19u)%513)*.001953125f; }
    float Elapsed() const { return ((n*27u+13u)%1523)*.0625f; }
    U Context() const { return 0xf1384762u ^ n*777779u; }
};
inline void Query(bool match,float distance,float maxDistance,float eye,bool secondary) {
    if (!match) std::abort();
    std::printf("%08x %08x %08x %d ",Bits(distance),Bits(maxDistance),Bits(eye),secondary);
}
inline void Show(char event,int camera=-1,int frame=-1,U first=0,U second=0) {
    std::printf("%c%d%d:%08x/%08x ",event,camera,frame,first,second);
}

template<class Test> int Run(int argc,char** argv,Test test) {
    const U count=argc>1?std::atoi(argv[1]):4096;
    for (U n=0;n<count;++n) {
        std::printf("%u ",n);
        test(Case{n});
        std::putchar('\n');
    }
    return 0;
}
} // namespace indicators

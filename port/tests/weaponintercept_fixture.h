#pragma once
#include "float_fixture.h"
namespace intercept {
using U=std::uint32_t;
using floats::Bits;
using floats::Print;
constexpr U count=27;
struct Vec { float x,y,z; };
struct Target {
    Vec p;
    U army,layer;
    float damage,max;
    bool dead;
};
struct Sample {
    U flags,stop;
    bool mark,water;
    float min,max,tracking,damage;
    Target t[count];
    explicit Sample(U i) {
        floats::Random random{2733*i+712351};
        constexpr U masks[]{8,16,24,127,1,9,17,127};
        auto amount=[&] { return float(random.Next()%17)*.25f; };
        flags=masks[i%8];stop=(i/8)%18;mark=i%3!=0;water=i%5!=0;
        max=(i%4==0)?36:float(3+random.Next()%23);
        min=float(random.Next()%5);tracking=amount();damage=amount();
        for (auto& v:t) {
            v.p={float(8+random.Next()%48),float(int(random.Next()%9)-4),float(8+random.Next()%48)};
            v.army=(random.Next()%4)==0?2:1;
            v.layer=masks[random.Next()%2];
            v.damage=amount();v.max=amount();v.dead=random.Next()%7==0;
        }
        if (!(i%7)) {
            t[1]={{35,0,32},1,8,0,2,false};
            t[2]={{29,0,32},1,8,0,2,false};
        }
    }
};
template<class T> int Cases(int argc,char** argv) {
    T test;
    U n=argc>1?U(std::atoi(argv[1])):2048;
    for (U i=0;i<n;++i) {
        Sample s(i);
        test.Prepare(s);
        for (int j=0;j<4;++j) test.Choose();
        std::putchar('\n');
    }
    return 0;
}
} // namespace intercept

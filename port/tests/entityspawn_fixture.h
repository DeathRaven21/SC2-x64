#pragma once
#include "float_fixture.h"
#include <array>

namespace spawn {
using U=std::uint32_t;
using floats::Print;
using floats::Bits;
#define Check(ok) do { if (!(ok)) { std::fprintf(stderr,"entityspawn line %d: %s\n",__LINE__,#ok);std::abort(); } } while (false)

struct Scenario {
    U kind,mask,prefix,tick,test,shape;
    const char *id,*description;
    float sizes[3],offset[3];
};

template<class T> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    floats::Random random{0x75dec0};
    T world;
    constexpr U armies[]{0,1,2,0xfe,0xff};
    for (U i=0;i<n;++i) {
        Scenario s{};
        s.kind=i%3;
        s.mask=random.Next()|1;
        s.prefix=((i%6)<<28)|(armies[i%5]<<20);
        s.tick=random.Next();
        s.test=random.Next()%6;
        s.shape=(i/3)%4;
        s.id=(i&4) ? "/projectiles/prototype3.bp" : "u";
        s.description=(i&16)?"":(i&8)?"medium":"third variation, long name";
        for (int j=0;j<3;++j) {
            s.sizes[j]=float(random.Next()%1024+1)/128.f;
            s.offset[j]=float(int(random.Next()%2048)-512)/128.f;
        }
        world.Run(s,i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace spawn

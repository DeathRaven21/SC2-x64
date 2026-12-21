#pragma once
#include "float_fixture.h"

namespace navdest {
using U=std::uint32_t;
struct Data {
    bool air,agent,group,alt;
    U status,flags,cell;
    float goal[3],point[3];
    int area[4];
    Data(U n,floats::Random& gen) {
        air=n&1;agent=n&2;group=n&4;alt=n&8;
        status=n%3;flags=gen.Next()&255;cell=gen.Next();
        for (int k=0;k<3;++k) {
            goal[k]=float(int(gen.Next()%512)-256)*.25f;
            point[k]=float(int(gen.Next()%512)-256)*.25f;
        }
        switch (n%19) {
        case 1: goal[0]=floats::FromBits(0x7f800123); break;
        case 2: goal[2]=floats::FromBits(0xff800000); break;
        case 3: goal[2]=1.e10f; break;
        case 4: goal[0]=-1.5f;goal[2]=0.5f; break;
        case 5: goal[0]=0x1p31f;break;
        }
        area[0]=int(gen.Next()%64)-32;
        area[1]=int(gen.Next()%64)-32;
        area[2]=area[0]+int(gen.Next()%20)-2;
        area[3]=area[1]+int(gen.Next()%20)-2;
        if (!(n%11)) { area[2]=area[0]+1;area[3]=area[1]+1; }
    }
};
template<class Runner> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):2048;
    floats::Random gen{0x83aa80};
    for (int i=0;i<n;++i) {
        Data d(i,gen);
        Runner r(d);
        floats::Print(r.Goal());
        floats::Print(r.Cell());
        floats::Print(r.Point());
        floats::Print(r.Target());
        for (int k=-1;k<=1;++k) {
            if (k>=0) r.Move(k);
            floats::Print(r.Flags());
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace navdest

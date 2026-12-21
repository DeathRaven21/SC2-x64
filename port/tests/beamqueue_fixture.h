#pragma once
#include "particle_render_fixture.h"

namespace beamqueue {
using namespace rendertest;
struct BeamData {
    float values[44],parameters[2],repeat;
    int blend;
    bool separate;
    U texture[2];
};
struct Case {
    std::vector<BeamData> beams;
    U seed;
    float time;
    Case(Random& r,U n) : seed(n),time(r.Value()/500) {
        unsigned count=n%31==1 ? 251 : n%31==2 ? 503 : r.Next()%22;
        if (!n) count=0;
        beams.resize(count);
        for (auto& b:beams) {
            for (auto& value:b.values) value=r.Value()/300;
            if (n%11==0) b.values[36]=FromBits(0x7f800005u);
            b.parameters[0]=r.Value();
            b.parameters[1]=r.Value();
            b.repeat=r.Next()%3 ? r.Value() : 0;
            b.separate=r.Next()&1;
            if (count>250) {
                b.texture[0]=3;
                b.texture[1]=0;
                b.blend=2;
            } else {
                b.texture[0]=r.Next()%5;
                b.texture[1]=r.Next()%5;
                b.blend=int(r.Next()%7)-1;
            }
        }
    }
};
void Test(const Case&);
inline int Run(int argc,char** argv) {
    Random r{0x4be830};
    const int n=argc>1 ? std::atoi(argv[1]) : 256;
    for (int i=0;i<n;++i) {
        Begin(i);
        Test(Case(r,i));
        std::puts("");
    }
    return 0;
}
} // namespace beamqueue

#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <climits>

namespace debugquads {
using U=std::uint32_t;
using Vec=gpg::Vector3;
struct Tile { Vec corners[4]; U color; };
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Terrain {
    std::uint16_t data[121]{};
    int width,height;
    explicit Terrain(floats::Random& r) {
        width=1+int(r.Next()%11);
        height=1+int(r.Next()%11);
        for (auto& h:data) h=std::uint16_t(r.Next());
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U k=0;k<count;++k) {
        floats::Random random{k*31337+131};
        Terrain map(random);
        Driver d(map);
        floats::Print(d.Step(k%37));
        floats::Print(d.Step(random.Next()));
        for (U j=0;j<3+k%39;++j) {
            int x=int(random.Next()%19)-4;
            int z=int(random.Next()%19)-4;
            int size=1+int(random.Next()%15);
            Tile t{{d.Point(x+size,z),d.Point(x+size,z+size),d.Point(x,z+size),d.Point(x,z)},random.Next()};
            if (j%4==3) d.Insert(random.Next()%(j+1),t);
            else {
                if (j==1 && k%3==1) t.corners[1].x=floats::FromBits(0x7f800001+k);
                d.Add(t);
            }
        }
        floats::Print(d.Point(INT_MIN,INT_MAX));
        floats::Print(d.Point(INT_MAX,INT_MIN));
        d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace debugquads

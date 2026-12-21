#pragma once
#include "float_fixture.h"
#include <vector>

namespace heightmap {
using floats::Print;
template<class Map>
void Dump(Map& m) {
    for (int i=0;i<m.Width()*m.Height();++i) std::printf("%04x",m.Data()[i]);
    std::putchar(' ');
    for (int lod=1;lod<=m.LevelCount();++lod) {
        const auto& l=m.GetLevel(lod);
        std::printf("%dx%d ",l.width,l.height);
        for (int i=0;i<l.width*l.height;++i) Print(l.ranges[i]);
    }
}

template<class Map>
int Run(int argc,char** argv) {
    unsigned count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random rng{0x49dfa0};
    for (unsigned i=0;i<count;++i) {
        int x=1<<(rng.Next()%6),z=1<<(rng.Next()%6);
        if (x==1 && z==1) z=2;
        Map m(x,z);
        if (m.Width()!=x+1 || m.Height()!=z+1) std::abort();
        Print(m.LevelCount());
        for (int k=0;k<(x+1)*(z+1);++k) {
            if (m.Data()[k]!=0) std::abort();
            m.Data()[k]=uint16_t(rng.Next());
        }
        m.UpdateRanges({-1,-3,x+2,z+4});
        Dump(m);
        int x0=int(rng.Next()%(x+5))-4,z0=int(rng.Next()%(z+5))-4;
        int x1=x0+int(rng.Next()%(x+2)),z1=z0+int(rng.Next()%(z+2));
        float v=rng.Value();
        if (i%7==1) v=floats::FromBits(0x7f801234u);
        if (i%7==2) v=511.996f;
        m.Fill({x0,z0,x1>x+1 ? x+1 : x1,z1},v);
        Dump(m);
        int stride=x+8;
        std::vector<uint16_t> source(stride*(z+6));
        for (auto& h:source) h=uint16_t(rng.Next());
        m.Copy({x0,z0,x1>x ? x : x1,z1>z ? z : z1},source.data(),stride);
        Dump(m);
        for (int lod=0;lod<=m.LevelCount();++lod) {
            for (int k=0;k<4;++k) {
                int c=int(rng.Next()%(x+7))-3,r=int(rng.Next()%(z+7))-3;
                if (k==0) c=r=0;
                if (k==1) c=r=-1;
                Print(m.Range(c,r,lod));
                Print(m.Bounds(c,r,lod));
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace heightmap

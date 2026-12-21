#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <vector>

namespace ranks {
using floats::Print;
using Index=unsigned;
struct Case {
    gpg::Vector3 vertices[128]{};
    std::vector<Index> groups[3];
    int slot,live;
};

inline void Vertex(int index,int slot,float score,int live,unsigned count) {
    std::printf("%d,%d,%08x,%d,%u ",index,slot,floats::Bits(score),live,count);
}

template<class T> void Indices(T first,T last) {
    for (;first!=last;++first) std::printf("%u,",unsigned(*first));
    std::puts("");
}

void Test(const Case& c);
inline int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random r{0x492920};
    for (int i=0;i<count;++i) {
        Case c{};
        c.slot=i%34-2;
        c.live=int(r.Next()%5000+1);
        for (int j=0;j<3;++j) {
            unsigned vertices=(i%5==0) ? 64 : r.Next()%64+1;
            unsigned n=r.Next()%35;
            if (i%11==0) n=0;
            if (i%11==1) n=32;
            for (unsigned k=0;k<n*3;++k)
                c.groups[j].push_back(i%11==1 ? k%64 : r.Next()%vertices);
        }
        Test(c);
    }
    return 0;
}
} // namespace ranks

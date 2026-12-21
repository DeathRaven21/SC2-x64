#pragma once
#include "debuggrid_fixture.h"
#include <algorithm>
#include <vector>

namespace debugnavfield {
using debuggrid::U;
using debuggrid::Print;
using B=std::uint8_t;
struct Case : debuggrid::Case {
    std::vector<B> costs,flow;
    int ox,oz,w,h,gx,gz;
    bool debugPaths;
    float elevation;
    explicit Case(U i) : debuggrid::Case(i) {
        if (i%7!=1) {
            width=std::min(width,32);
            height=std::min(height,32);
        }
        const float depth[]{0,74.999f,75,75.001f,149.999f,150,199,200,300,400,499,
                            500,500.01f,900,0,-4,0};
        if (i%17!=16) scale={0,0,0,depth[i%17]};
        debugPaths=i%6==1;
        elevation=i%5==0 ? 100.f : 87.f;
        ox=i%3==0 ? -1 : int(i%4);
        oz=i%4==0 ? -2 : int(i%5);
        gx=i%2==0 ? 1 : width/2;
        gz=i%3==0 ? 2 : height/2;
        w=(i%9==2 ? width/2:width)+1;
        h=(i%9==5 ? height/2:height)+1;
        costs.resize(width*height);
        flow.resize(w*h);
        floats::Random random{0x72d580+i};
        for (auto& value:costs)
            value=B(255-random.Next()%9);
        for (auto& value:flow)
            value=B(random.Next());
    }
    template<class Map> void Init(Map& m) const {
        floats::Random r{0x72cfe0+n};
        for (int i=0;i<m.Width()*m.Height();++i)
            m.Data()[i]=std::uint16_t(90*128+(i%3==0 ? 0:r.Next()%(128*15)));
        m.UpdateRanges({0,0,m.Width(),m.Height()});
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):256;
    for (U n=0;n<count;++n) {
        Case c(n);
        Driver d(c);
        d.Draw(c);
    }
    return 0;
}
} // namespace debugnavfield

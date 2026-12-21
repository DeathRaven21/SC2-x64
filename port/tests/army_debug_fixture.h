#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace armydebug {
using anires::U;
using anires::Check;
using Vec=gpg::Vector3;
constexpr const char* names[]{"LandGraph","AirGraph","AmphibiousGraph","NavalGraph",""};
constexpr const char* nodes[]{"a","b","c"};
struct Case {
    int w,h,x,z,type;
    bool rect,focus,hidden,missingEdge;
    std::vector<uint16_t> heights;
    std::vector<Vec> data;
    Vec pos[3];
    const char* Graph() const { return (anires::sequence%9==5) ? "Absent" : names[type]; }
    Case(U n,floats::Random& r) {
        w=24+int(r.Next()%100);h=24+int(r.Next()%100);
        x=int(r.Next()%15);z=int(r.Next()%15);
        type=n%5;rect=n%3!=0;focus=n%4!=0;hidden=n%7==0;missingEdge=n%11==0;
        for (int i=0;i<(w+1)*(h+1);++i) heights.push_back(std::uint16_t(r.Next()));
        for (U i=0;i<(n%7)*2;++i) data.push_back({r.Value(),r.Value(),r.Value()});
        for (auto& p:pos) p={r.Value(),r.Value(),r.Value()};
    }
};
template<class Host> int Cases(int argc,char** argv) {
    floats::Random r{0x630040};
    for (int i=0,n=argc>1 ? std::atoi(argv[1]):256;i<n;++i) {
        anires::sequence=i;
        Case c(i,r);
        Host h(c);
        h.Playable();
        h.Dump(false);
        h.Attack();
        h.Dump(false);
        h.Graph();
        h.Copy(i);
        h.Dump(c.missingEdge);
        std::puts("");
    }
    return 0;
}
} // namespace armydebug

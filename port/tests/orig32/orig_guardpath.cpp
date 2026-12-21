#include "cmdpath.h"
#include <cstring>
#include "../guardpath_fixture.h"

namespace cmdpath {
struct Guard : Test32 {
    void Adjust(Data& d,Pair from,Pair to,U span,bool absent) {
        auto j=d.type;
        // The reference reads all eight neighboring bytes, including a
        // row beyond the grid at an edge. Give it a blocked outer ring.
        B padded[area+2*(width+1)];
        std::memset(padded,255,sizeof padded);
        std::memcpy(padded+width+1,d.regions[j],area);
        regions[j]={width,height,0,std::int16_t(d.originX),std::int16_t(d.originZ),padded+width+1};
        costs[j]={width,height,0,std::int16_t(d.originX),std::int16_t(d.originZ),d.costs[j]};
        Pair a=from,b=to;
        Result(1,a,b);Show(span);Show(d.limit);
        bool region=Call(0xb58380,{P(&b),0,0,0,0,P(&regions[j])},{P(&a)})&255;
        Result(region,a,b);
        bool cost=region && (Call(0xb56350,{P(&costs[j]),0,0,0,0,P(&b)},{P(&a),d.limit,span})&255);
        Result(cost,a,b);a=from;b=to;
        bool ok=Call(0x83b330,{},{j,P(&a),P(&b),span,d.limit})&255;
        Result(ok,a,b);
        U agent[0xf8/4]{},u=actor.Obj();
        std::memcpy(&Word(P(agent)+0x19),&from,4);
        Word(u+0x768)=absent?0:P(agent);
        Word(u+0x35c)=j;
        b=to;
        ok=Call(0x83b3a0,{0,u,span},{P(&b),d.limit})&255;
        std::memcpy(&a,&Word(P(agent)+0x19),4);
        Result(ok,a,b);
    }
};
} // namespace cmdpath

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    int rc=cmdpath::Pairs<cmdpath::Guard>(argc,argv);
    Call(0x10bf0d0);Call(0x10bf0f0);
    return rc;
}

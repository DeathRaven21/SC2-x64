#include "ai_marker.h"
#include "../markerheap_fixture.h"

namespace markerheap {
struct Original {
    marker32::Mark items[limit]{};
    U nodes[limit][20]{},open[limit]{};
    void Add(U i,float x,float z,float cost,const std::string& name) {
        items[i].x=x;items[i].y=float(i);items[i].z=z;
        stats32::Init(items[i].name,name.c_str());
        nodes[i][18]=marker32::Utility::Bits(cost);
        open[i]=P(nodes[i]);
    }
    void Sort(Digest& out,U count,U budget,float x,float z) {
        float point[]{x,0,z};
        Call(0x91a820,{},{P(items),P(items+count),budget,P(point)});
        Call(0x91a710,{},{P(open),P(open+count),budget,0});
        for (U i=0;i<count;++i) {
            out.Marker(items[i].name.c_str(),items[i].y);
            out.Node((open[i]-P(nodes))/sizeof(nodes[0]));
            Call(0x9140a0,{0,0,0,0,P(items+i)});
        }
    }
};
} // namespace markerheap
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return markerheap::Run<markerheap::Original>(argc,argv);
}

#include "markerheap_fixture.h"
#include "../src/moho/AiMarker.h"
#include "gpg/Sort.h"

namespace markerheap {
using namespace Moho;
struct Native {
    AiMarker items[limit];
    STreeNode nodes[limit];
    const STreeNode* open[limit];
    void Add(U i,float x,float z,float cost,const std::string& name) {
        items[i].mName=name;
        items[i].mPosition={x,float(i),z};
        nodes[i].mValue48=cost;
        open[i]=nodes+i;
    }
    void Sort(Digest& out,U count,U budget,float x,float z) {
        auto distance=[&](const AiMarker& m) {
            float dx=m.mPosition.x-x,dz=m.mPosition.z-z;
            return dz*dz+dx*dx;
        };
        gpg::sort_detail::SortRange(items,items+count,budget,
            [&](const AiMarker& a,const AiMarker& b) { return distance(a)<distance(b); });
        gpg::sort_detail::SortRange(open,open+count,budget,
            [](const STreeNode* a,const STreeNode* b) { return a->mValue48>b->mValue48; });
        for (U i=0;i<count;++i) {
            out.Marker(items[i].mName.c_str(),items[i].mPosition.y);
            out.Node(U(open[i]-nodes));
        }
    }
};
} // namespace markerheap
int main(int argc,char** argv) { return markerheap::Run<markerheap::Native>(argc,argv); }

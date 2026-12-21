#include "geometree_fixture.h"
#include "../src/moho/Geometree.h"
#include <stdexcept>
namespace geo {
using namespace Moho::draw;
using Range=Geometree::Range;

void Test(const Case& c) {
    Geometree tree(c.render,c.collision,c.diagonal);
    std::printf("%u,%u ",tree.renderThreshold,tree.collisionThreshold);
    Print(tree.maxDiagonal);
    Print(tree.centroid);
    const auto* cursor=c.bytes.data();
    auto end=cursor+c.bytes.size();
    if (!tree.ReadNodes(cursor,end) || cursor!=end) std::abort();
    Trace(*tree.root);
    std::puts("");
    // Truncated records and invalid index references must stay bounded.
    auto* saved=tree.root.get();
    cursor=c.bytes.data();
    if (tree.ReadNodes(cursor,end-1) || tree.root.get()!=saved || cursor!=c.bytes.data()) std::abort();
    try { tree.mesh.GetIndex(0); std::abort(); } catch (const std::out_of_range&) {}
    tree.mesh.baseIndex=c.base;
    tree.mesh.indices=c.indices.data();
    tree.mesh.indexCount=c.indices.size();
    tree.RefreshRanges();
    Trace(*tree.root);
    std::puts("");

    Frustum f;
    f.planes.resize(c.planes.size(),{});
    for (unsigned i=0;i<c.planes.size();++i) f.planes[i]=c.planes[i];
    f.Rebuild();
    Print(tree.VisibleRange(f));
    Print(tree.VisibleRange(c.sphere));
    for (int k=0;k<3;++k) {
        std::vector<Range> out;
        if (c.append) out.push_back({1,9,0,0});
        if (!k) tree.VisibleRanges(f,out,c.gap,c.threshold);
        if (k==1) tree.VisibleRanges(c.sphere,out,c.gap,c.threshold);
        if (k==2) tree.VisibleRanges(c.sphere,f,out);
        std::printf("%u ",unsigned(out.size()));
        for (auto& v:out) Print(v);
    }
    if (c.reset) { tree.Reset(); tree.Reset(); }
    std::printf("%d\n",bool(tree.root));
}
}
int main(int argc,char** argv) { return geo::Run(argc,argv); }

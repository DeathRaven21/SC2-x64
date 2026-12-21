#include "geometree.h"
#include "../geometree_fixture.h"
namespace geo {
using namespace geo32;

void Test(const Case& c) {
    Tree tree(c.render,c.collision,c.diagonal);
    std::printf("%u,%u ",tree.renderThreshold,tree.collisionThreshold);
    Print(tree.maxDiagonal);
    Print(tree.centroid);
    const auto* cursor=c.bytes.data();
    tree.Read(cursor);
    if (cursor!=c.bytes.data()+c.bytes.size()) std::abort();
    Trace(*tree.root);
    std::puts("");
    tree.baseIndex=c.base;
    tree.indices=c.indices.data();
    tree.RefreshRanges();
    Trace(*tree.root);
    std::puts("");

    struct Camera { unsigned unused[216]{}; planes32::Frustum world; } camera;
    auto& f=camera.world;
    f.planes.resize(c.planes.size(),{});
    for (unsigned i=0;i<c.planes.size();++i) f.planes.mStart[i]=c.planes[i];
    f.Rebuild();
    Range range{};
    Call(0x490f20,{P(&range),0,P(&camera),0,P(&tree)});
    Print(range);
    Call(0x490f70,{P(&range),P(&tree)},{P(&c.sphere)});
    Print(range);
    for (int k=0;k<3;++k) {
        Range items[64]{{1,9,0,0}};
        Buffer<Range> out{0,items,items+c.append,items+64};
        if (!k) Call(0x490fb0,{P(&camera),0,P(&tree)},{P(&out),c.gap,c.threshold});
        if (k==1) Call(0x491010,{0,P(&tree),c.threshold},{P(&c.sphere),P(&out),c.gap});
        if (k==2) Call(0x491050,{P(&camera),0,P(&tree)},{P(&c.sphere),P(&out)});
        std::printf("%u ",out.size());
        for (auto p=out.first;p!=out.last;++p) Print(*p);
    }
    if (c.reset) { tree.Reset(); tree.Reset(); }
    std::printf("%d\n",bool(tree.root));
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv)) || !OrigTlsBlock()) return 2;
    Call(0x1097ec0);
    return geo::Run(argc,argv);
}

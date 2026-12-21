#include "geometree.h"
#include "../geobuild_fixture.h"

namespace geobuild {

static void __cdecl Capture(const char* message,...) { Warning(message); }

void Test(const Case& c) {
    using geo32::Buffer;
    geo32::Node node;
    node.box=c.box;
    node.triangles=unsigned(c.indices.size()/3);
    auto first=c.indices.data(),last=first+c.indices.size();
    Buffer<const Index> indices{0,first,last,last};
    for (unsigned mode=0;mode<9;++mode) {
        auto left=c.box,right=c.box;
        Call(0x492740,{0,P(&right.low),P(&left.high),0,mode},{P(&node)});
        Print(left);
        Print(right);
        unsigned d=Call(0x4923f0,{mode},{P(&node),P(&indices),P(c.vertices.data())});
        std::printf("%u ",d);
    }
    std::puts("");
    geo32::Tree tree(c.render,c.collision,c.diagonal);
    Buffer<Index> out;
    if (c.prefix) {
        Call(0x495f30,{0,P(&out)},{c.prefix});
        for (unsigned i=0;i<c.prefix;++i) *out.last++=~0u;
    }
    unsigned result=Call(0x490350,{0,0,0,0,P(&tree)},
                         {P(c.vertices.data()),P(first),unsigned(c.indices.size()),P(&out)});
    if (tree.ranks.size() || tree.recent.size()) std::abort();
    Trace(tree,(result&255)!=0,out.first,out.last);
    Call(0x4960b0,{0,0,0,0,P(&out)});
}
} // namespace geobuild
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x1097ec0);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(&geobuild::Capture));
    return geobuild::Run(argc,argv);
}

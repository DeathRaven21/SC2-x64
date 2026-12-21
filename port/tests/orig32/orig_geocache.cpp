#include "geometree.h"
#include "../geocache_fixture.h"

namespace ranks {
using geo32::Buffer;
struct Record {
    const gpg::Vector3* source;
    int slot;
    float score;
    int live;
    Buffer<Index> triangles;
};
static_assert(sizeof(Record)==32);

void Test(const Case& c) {
    Record v{};
    Call(0x493010,{P(&v)});
    v.slot=c.slot;
    v.live=c.live;
    Call(0x493050,{0,0,0,0,P(&v)});
    Print(v.score);
    auto reserve=[&](unsigned n) { Call(0x495f30,{0,P(&v.triangles)},{n}); };
    reserve(4);
    *v.triangles.last++=c.live;
    reserve(16);
    reserve(2);
    std::printf("%u %u ",unsigned(v.triangles.limit-v.triangles.first),v.triangles.first[0]);
    Call(0x493020,{0,0,0,0,P(&v)});
    if (v.triangles.first || v.triangles.last || v.triangles.limit) std::abort();

    geo32::Tree tree(20,10,15);
    Buffer<Index> out;
    Call(0x495f30,{0,P(&out)},{4});
    *out.last++=42;
    *out.last++=73;
    for (int i=0;i<3;++i) {
        auto p=c.vertices+(i==2 ? 64 : 0);
        auto& faces=c.groups[i];
        Buffer<const Index> input{0,faces.data(),faces.data()+faces.size(),faces.data()+faces.size()};
        Call(0x492920,{},{P(&tree),P(&input),P(p),P(&out)});
        auto last=reinterpret_cast<const Record*>(tree.ranks.last);
        for (auto r=reinterpret_cast<const Record*>(tree.ranks.first);r!=last;++r)
            Vertex(int(r->source-c.vertices),r->slot,r->score,r->live,r->triangles.size());
        std::puts("");
        Indices(tree.recent.first,tree.recent.last);
        Indices(out.first,out.last);
    }
    Call(0x496170,{0,0,0,0,P(&tree.ranks)});
    Call(0x4960b0,{0,0,0,0,P(&tree.recent)});
    Call(0x4960b0,{0,0,0,0,P(&out)});
    if (tree.ranks.first || tree.recent.first || out.first) std::abort();
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return ranks::Run(argc,argv);
}

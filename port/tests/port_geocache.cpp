#include "geocache_fixture.h"
#include "../src/moho/GeometreeCache.h"

namespace ranks {
using Moho::draw::GeometreeCache;
void Test(const Case& c) {
    GeometreeCache::Vertex v;
    v.slot=c.slot;
    v.live=c.live;
    v.UpdateScore();
    Print(v.score);
    v.triangles.reserve(4);
    v.triangles.push_back(c.live);
    v.triangles.reserve(16);
    v.triangles.reserve(2);
    std::printf("%u %u ",unsigned(v.triangles.capacity()),v.triangles[0]);

    GeometreeCache cache;
    std::vector<Index> output{42,73};
    for (int i=0;i<3;++i) {
        auto p=c.vertices+(i==2 ? 64 : 0);
        cache.Append(p,64,c.groups[i],output);
        for (auto& r:cache.vertices)
            Vertex(int(r.source-c.vertices),r.slot,r.score,r.live,unsigned(r.triangles.size()));
        std::puts("");
        Indices(cache.recent.begin(),cache.recent.end());
        Indices(output.begin(),output.end());
    }
}
}
int main(int argc,char** argv) { return ranks::Run(argc,argv); }

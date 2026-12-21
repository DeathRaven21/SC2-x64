#include "debug_draw.h"
#include "../debugquads_fixture.h"

namespace debugquads {
struct Original {
    struct HeightField { const std::uint16_t* data; int width,height; } field;
    debugdraw::Queue q{};
    explicit Original(const Terrain& map) : field{map.data,map.width,map.height} {}
    ~Original() { std::free(q.quads.begin); }
    U Step(U n) { return Call(0x72cf80,{0,0,n}); }
    Vec Point(int x,int z) {
        Vec p{};
        Check(Call(0x72cd80,{P(&p),0,0,0,P(&field)},{U(x),U(z)})==P(&p));
        return p;
    }
    void Add(const Tile& tile) {
        auto* v=tile.corners;
        Call(0x72ca90,{P(v+3),P(v+2),0,0,P(v)},{P(&q),P(v+1),tile.color});
    }
    void Insert(U index,const Tile& tile) {
        U result=0;
        Check(Call(0x72f6e0,{0,0,0,0,0,P(&q.quads)},{P(&result),P(q.quads.begin+index),P(&tile)})==P(&result));
        Check(result==P(q.quads.begin+index));
    }
    void Trace() {
        for (auto* p=q.quads.begin;p!=q.quads.end;++p) floats::Print(*p);
        Call(0x457e00,{0,0,0,0,P(&q)});
        Check(q.quads.begin==q.quads.end);
    }
};
} // namespace debugquads

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return debugquads::Run<debugquads::Original>(argc,argv);
}

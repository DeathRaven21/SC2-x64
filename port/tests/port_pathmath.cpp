#include "pathmath_fixture.h"
#include "../src/moho/AiPathMath.h"

int main(int argc,char** argv) {
    using namespace Moho::path_math;
    using namespace pathmath;
    return Cases<Moho::Vector2f>(argc>1?std::atoi(argv[1]):2048,[](auto p,auto b,float s) {
        auto v=p;
        Pair(Moho::Vector2f{p.x,p.y});                                         // 0xb925b0
        Pair(Negate(p));
        Pair(AddTo(v,b));
        Pair(Add(p,b));
        Pair(Scale(p,s));
        v=p;
        Pair(ScaleBy(v,s));
        std::printf("%08x ",Bits(Dot(p,b)));
        Pair(Project(p,b));
        Pair(Perpendicular(b,p));
        v=p;
        std::printf("%d ",Normalize(v,s));
        Pair(v);
        v=p;
        std::printf("%d ",Limit(v,s));
        Pair(v);
    });
}

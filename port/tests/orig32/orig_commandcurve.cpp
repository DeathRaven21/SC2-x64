#include "shape_batch.h"
#include "../commandcurve_fixture.h"

namespace commandcurve {
struct Original : shapes::Session {
    void Draw(Trial& t) {
        float out[3];
        Call(0xa2f640,{0,P(t.matrix),P(t.p[3]),0,P(t.p[2]),P(t.p[1])},
             {P(out),floats::Bits(t.time),P(t.p[0])});
        floats::Print(out);
        *reinterpret_cast<int*>(0x15267f8)=t.segments;
        Call(0xa277a0,{0,0,0,0,P(t.p[3]),P(t.p[2])},
             {P(this),P(t.p[0]),P(t.p[1]),floats::Bits(t.width),t.color,
              floats::Bits(t.start),floats::Bits(t.repeat)});
        Show(vertices.size(),indices.size(),vertices.start,indices.start);
        Clear();
    }
};
} // namespace commandcurve
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    shapes::InitShapes();
    return commandcurve::Run<commandcurve::Original>(argc,argv);
}

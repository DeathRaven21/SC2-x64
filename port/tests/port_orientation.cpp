#include "../src/moho/Orientation.h"
#include "orientation_fixture.h"

namespace orientation {
using namespace Moho::draw;
void Test(const Input<Rotation>& t) {
    Print(Orientation(t.yaw,t.pitch));
    Print(OrientFromDir(t.from));
    auto v=Direction(t.yaw,t.pitch);
    Print(v);
    M m{{t.from,t.to,v}};
    BuildAxes(m,t.from);
    Print(m);
    HorizontalAxes(m,t.from);
    Print(m);
    Print(Pitch(t.from));
    Print(Pitch(t.q));
    Print(ApproxAsin(t.asin));
    Print(AlignDirections(t.from,t.to));
    auto q=t.q;
    AlignUp(q,t.to);
    Print(q);
}
} // namespace orientation

int main(int argc,char** argv) {
    return orientation::Run<orientation::Rotation>(argc,argv,orientation::Test);
}

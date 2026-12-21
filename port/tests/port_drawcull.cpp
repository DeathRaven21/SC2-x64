#include "drawcull_fixture.h"
#include "../src/moho/DrawCull.h"

namespace drawcull {
using namespace Moho::draw;
void Test(const Input& t) {
    Frustum f;
    f.planes.InsertRange(f.planes.begin(),t.planes,t.planes+t.count);
    f.Rebuild();
    Box3f b{t.center,{t.axis[0],t.axis[1],t.axis[2]},t.extent};
    Print(U(Visible(f,b)));
    Print(U(Visible(f,t.sphere)));
    Print(U(Visible(f,t.sphere,t.motion)));
    Print(U(Visible(f,t.box)));
    U mask=t.mask;
    Print(U(Cull(f,t.box,mask)));
    Print(mask);
    Print(U(Visible(f,t.box,t.mask)));
    Ray r{t.origin,t.direction,t.minimum,t.maximum};
    Point2 times{101,-102};
    Print(IntersectLine(f,r,&times));
    Print(times);
    Print(IntersectRay(f,r,&times));
    Print(times);
    Print(U(IntersectsLine(f,r)));
    Print(U(IntersectsRay(f,r)));
    Print(U(ClipRay(r,t.box)));
    Print(r);
}
} // namespace drawcull

int main(int argc,char** argv) { return drawcull::Run(argc,argv); }

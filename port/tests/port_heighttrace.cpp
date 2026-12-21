#include "../src/moho/HeightMap.h"
#include "../src/moho/HeightPlane.h"
#include "../src/moho/Frustum.h"
#include "heighttrace_fixture.h"

namespace heighttrace {
using namespace Moho;
static void Test(HeightMap& m,const draw::Ray& r,Vector3 a,Vector3 b) {
    Print(draw::UnitCross(a,b));
    Print(draw::PlaneThrough(r.origin,a,b));
    float t=-999;
    Print(U(m.Trace(r,t)));
    Print(t);
    draw::Point2 times{1,-4};
    Print(m.Intersect(r,&times));
    Print(times);
    Print(m.Intersect(r,nullptr));
}
} // namespace heighttrace

int main(int argc,char** argv) {
    return heighttrace::Run<Moho::HeightMap,Moho::draw::Ray>(argc,argv,heighttrace::Test);
}

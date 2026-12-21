#include "height_map.h"
#include "frustum.h"
#include "../heighttrace_fixture.h"

namespace heighttrace {
using namespace terrain32;
static void Test(Map& m,const planes32::Ray& r,Vector3 a,Vector3 b) {
    Vector3 unit{};
    Call(0x4a1060,{0,P(&a)},{P(&unit),P(&b)});
    Print(unit);
    gpg::Plane plane{};
    Call(0x4a0e00,{P(&b),P(&a),0,0,P(&r.origin),P(&plane)});
    Print(plane);
    float t=-999;
    Print(Call(0x49ef50,{},{P(&m),P(&r.origin),P(&r.direction),floats::Bits(r.minimum),
                           floats::Bits(r.maximum),P(&t)})&255u);
    Print(t);
    float times[2]{1,-4};
    Vector3 point{};
    Call(0x49ee50,{P(&m),0,0,0,P(&r)},{P(&point),P(times)});
    Print(point);
    Print(times);
    Call(0x49ee50,{P(&m),0,0,0,P(&r)},{P(&point),0});
    Print(point);
}
} // namespace heighttrace

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x10671e0);
    return heighttrace::Run<terrain32::Map,planes32::Ray>(argc,argv,heighttrace::Test);
}

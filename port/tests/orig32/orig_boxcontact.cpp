#include "../boxcontact_fixture.h"
#include "orig32.h"

namespace contact {
struct Box { Vector3 center,axis[3],extent; };
void Test(const Box& a,const Box& b,Vector3 d) {
    float projection[2]{};
    Call(0x49d630,{P(&a),P(&d)},{P(projection),P(projection+1)});
    Print(projection);
    Vector3 support{};
    Call(0x49d3d0,{0,P(&support),P(&d)},{P(&a)});
    Print(support);
    float depth=-999;
    Print(Call(0x49d700,{0,0,P(&d),0,P(&depth)},{P(&a),P(&b)})&255u);
    Print(depth);
    float result[10]{1,-2,3,-4,5,-6,7,-8,9,-10};
    Print(Call(0x49c910,{0,0,0,0,P(result)},{P(&a),P(&b)})&255u);
    Print(result);
}
} // namespace contact

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return contact::Run<contact::Box>(argc,argv,contact::Test);
}

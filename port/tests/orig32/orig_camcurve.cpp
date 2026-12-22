#include "orig32.h"
#include "../camcurve_fixture.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return camcurve::Run(argc,argv,[](auto& m,float t,auto* p) {
        gpg::Vector3 result{};
        Call(0x9c86b0,{0,P(&m),P(p+3),0,P(p+2),P(p+1)},{P(&result),floats::Bits(t),P(p)});
        return result;
    });
}

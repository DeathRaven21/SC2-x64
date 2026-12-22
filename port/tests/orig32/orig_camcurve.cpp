#include "orig32.h"
#include "../camcurve_fixture.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gpg::Matrix4 basis{};
    Call(0x9c9b10,{P(&basis)});
    auto log=[](float v) { return CallF(0x9c9bd0,{},{floats::Bits(v)}); };
    return camcurve::Run(argc,argv,basis,log,[](auto& m,float t,auto* p) {
        gpg::Vector3 result{};
        Call(0x9c86b0,{0,P(&m),P(p+3),0,P(p+2),P(p+1)},{P(&result),floats::Bits(t),P(p)});
        return result;
    });
}

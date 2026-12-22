#pragma once
#include "float_fixture.h"
#include <string>
namespace bloomkernel {
using U=unsigned;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Name(U i) { return std::string((i*19)%57,char('A'+i%26)); }
inline std::string Value(U i) { return std::string((i*23)%43,char('a'+i%26)); }
template<class Host>
int Run(int argc,char** argv) {
    floats::Random random{0x9fc7c0};
    U n=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<n;++i) {
        float x=random.Value()*.01f,y=random.Value()*.01f;
        float sigma=random.Value()*.01f;
        if (i%31==2) sigma=0;
        if (i%47==3) sigma=floats::FromBits(1);
        if (i%59==8) x=y=0;
        if (i%13==0) sigma=random.Finite();
        if (i%43==9) x=floats::FromBits(0x7f800000);
        if (i%73==2) y=floats::FromBits(0x7fc19284);
        float gain=random.Value();
        if (i%13==6) gain=0;
        U w=i%2?random.Next():random.Next()%4096;
        U h=i%3?random.Next()%4096:random.Next();
        if (i%23==3) w=0;
        if (i%31==6) h=0;
        Host::CheckKernel(x,y,sigma,w,h,gain);
        Host::Defines(i,i%5);
        std::putchar('\n');
    }
    return 0;
}
} // namespace bloomkernel

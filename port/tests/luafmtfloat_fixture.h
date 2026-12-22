#pragma once
#include "float_fixture.h"
#include <string>
#include <limits>

namespace luafmt {
using floats::Bits;
using floats::FromBits;
using U=std::uint32_t;
inline constexpr const char* formats[]={
    "%g","%.9g","%.14g","%.1g","%.0g","%#.6g","%+015.9G","%-#16.6G",
    "%f","%.0f","%#.0f","%.1f","%.2f","%.6f","%.9f","%+.14f",
    "% 016.3f","%-#11.5f","%e","%.0e","%#.0E","%+.6E","%019.9e","%#20.14e",
    "%.17g","%.18g","%.24f","%.18E","%#22.19G","%.32f","%.32e","%.32g",
    "%#.0g","%#.1G","%#.2G","%#.3g","%#.4g","%#.5g","%#.9G","%#12g",
    "%+99.99f","%099.19g","%-#99.99E","%#.99g"
};
inline constexpr float samples[]={
    -54.14453125f,54.14453125f,2.5f,-2.5f,1.25f,-1.25f,.125f,-.125f,
    .0625f,-.0625f,9.5f,-9.5f,99.5f,-99.5f,999999.5f,-999999.5f,0.f,-0.f,
    .00009999999f,.0001f,1e-8f,1e-20f,9.999999f,3.14159274f,1.f,-1.f,100000.f,12345678.f,
    std::numeric_limits<float>::max(),std::numeric_limits<float>::min(),
    std::numeric_limits<float>::denorm_min()
};
inline std::string Program() {
    std::string code="function build(x) return ";
    for (auto* item:formats) {
        code+="string.format('";
        code+=item;
        code+="',x)..'|'..";
    }
    return code+"'' end";
}
template<class Host> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):8192;
    floats::Random random{0xfa4326eb};
    Host host;
    for (int i=0;i<count;++i) {
        float x;
        if (i<int(sizeof samples/sizeof *samples)) x=samples[i];
        else if (i<36) {
            constexpr U special[]{0x7f800000u,0xff800000u,0x7fc00000u,0xffc00000u,0x7fc00007u};
            x=FromBits(special[i-31]);
        }
        // Halfway cases at the final digit of the CRT's initial conversion.
        else if (i<292) x=100.f+float(2*(i-36)+1)/32768.f;
        else if (i<548) x=10.f+float(2*(i-292)+1)/65536.f;
        else if (i<804) x=1.f+float(2*(i-548)+1)/131072.f;
        else if (i&1) x=FromBits(random.Next()&0xfeffffffu);
        else x=float(int(random.Next()%40001u)-20000)/float(1u<<(random.Next()%19));
        auto result=host.Format(x);
        std::printf("%08x %s\n",Bits(x),result.c_str());
    }
    return 0;
}
} // namespace luafmt

#pragma once
#include "primitive_fixture.h"

namespace colreflect {
using primitives::Check;
using primitives::Print;
using gpg::Vector3;
using gpg::Sphere;
using U=uint32_t;
inline FILE* file;

inline int EnumValue(U index) {
    constexpr int values[]{0,1,2,3,-1,-2147483647,2147483647};
    return values[index%7];
}
inline void Trace(bool inject) {
    auto n=std::ftell(file);
    Check(n>0 && n<512);
    std::rewind(file);
    for (long i=0;i<n;++i) std::printf("%02x",std::fgetc(file));
    std::putchar(' ');
    if (inject) {
        // Inject raw signaling NaNs at sphere.radius or box.axis[2].z,
        // plus offset.z. Constructor loads use distinct x87 and SSE paths.
        std::rewind(file);
        unsigned char bytes[512]{};
        Check(std::fread(bytes,1,n,file)==size_t(n));
        U signaling=0x7f800001;
        int changed=0;
        for (long i=0;i+4<=n;++i) {
            U word;
            std::memcpy(&word,bytes+i,4);
            if (word==floats::Bits(987.625f)) {
                std::memcpy(bytes+i,&signaling,4);
                ++changed;
            }
        }
        Check(changed==1);
        std::memcpy(bytes+n-5,&signaling,4);
        std::rewind(file);
        Check(std::fwrite(bytes,1,n,file)==size_t(n));
    }
    std::rewind(file);
}
template<class Box,class Test>
int Run(int argc,char** argv,Test test,const char* name) {
    file=std::fopen(name,"w+b");
    if (!file) return 2;
    int result=primitives::Run<Box>(argc,argv,[=](auto s,U index) {
        if (!(index%13)) {
            s.box.axis[2].z=floats::FromBits(0xff811234u);
            s.sphere.radius=floats::FromBits(0x7fbfffffu);
            s.velocity0.x=-0.f;
        }
        if ((index/2)%4==1 && index%3==0) s.sphere.radius=s.box.axis[2].z=987.625f;
        std::rewind(file);
        test(s,index);
    });
    std::fclose(file);
    std::remove(name);
    return result;
}
} // namespace colreflect

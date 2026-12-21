#pragma once
#include "float_fixture.h"
#include <string>

namespace placement {
using U=uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Input {
    unsigned char x,z;
    float center[2],skirt[4];
    U count;
    bool random;
};
static constexpr const char* paths[]={"","../Alt.Mesh","/CASE/Alternative","./short","long\\name\\on\\disk\\test.mesh",
                                      "","../../Another/Test.MESH","ABCD"};
constexpr const char* mainMesh="unchanged/base";
constexpr const char* source="/units/Air/Test.bp";
template<class VM> int Run(int n) {
    floats::Random random{0x591940};
    VM vm;
    for (int i=0;i<n;++i) {
        if (i%991==0) vm.Seed(random.Next());
        Input data{};
        data.x=static_cast<unsigned char>(random.Next());
        data.z=static_cast<unsigned char>(random.Next());
        for (auto& v:data.center) {
            switch (i%6) {
                case 0: v=float(int(random.Next()%1001)-500)*.5f; break;
                case 1: v=floats::FromBits(random.Next()&0xfeffffff); break;
                case 2: v=random.Value()*77.f; break;
                default: v=random.Value(); break;
            }
        }
        for (auto& v:data.skirt) v=random.Value();
        if (i%3==0) data.skirt[2]=0;
        if (i%5==0) data.skirt[3]=-0.f;
        data.count=random.Next()%9;
        data.random=i%11!=0;
        auto name=vm.Sample(data);
        std::printf(" %s\n",name.c_str());
    }
    return 0;
}
} // namespace placement

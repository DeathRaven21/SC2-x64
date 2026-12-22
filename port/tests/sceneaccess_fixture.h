#pragma once
#include "float_fixture.h"

namespace sceneaccess {
using U=unsigned;
using floats::Print;
inline void Check(bool valid) { if (!valid) std::abort(); }
template<class T>
int Run(int argc,char** argv) {
    floats::Random random{0x9fde70};
    int count=argc>1?std::atoi(argv[1]):512;
    T scene;
    for (int i=0;i<count;++i) {
        scene.Terrain(1+random.Next()%140,1+random.Next()%128,(i&1)!=0,
                      floats::FromBits(random.Next()));
        U a=random.Next()%4,b=random.Next()%4;
        scene.Publish(a,b);
        scene.Publish(a,b);
        scene.Publish(b,a);
        scene.Publish(a,a);
        scene.Publish(0,0);
        std::puts("");
    }
    return 0;
}
} // namespace sceneaccess
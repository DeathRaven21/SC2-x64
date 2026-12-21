#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace caminput {
using floats::Print;
using gpg::Vector3;
struct Trial {
    int w,h,mode;
    float width,height,lod,dx,dy,steps,zoom,yaw,pitch,limit;
    bool defeated,controller,expanded,changePitch,fps;
};

template<class Test>
int Run(int argc,char** argv,Test check) {
    floats::Random r{0x9ba880};
    for (int i=0,n=argc>1?std::atoi(argv[1]):2048;i<n;++i) {
        Trial t{128<<int(r.Next()%5),128<<int(r.Next()%5),i%5,
                float((1+r.Next()%8)*256),float((1+r.Next()%9)*144),
                .5f+float(r.Next()%64)*.03125f,r.Value(),r.Value(),r.Value()*.01f,
                float(r.Next()%8192)*.0625f,r.Value()*.005f,r.Value()*.002f,
                i%3?float(80+r.Next()%1024):-1.f,(i&1)!=0,(i&2)!=0,(i&4)!=0,(i&8)!=0,(i&16)!=0};
        if (i%7==0) t.steps=-1;
        if (i%11==0) t.steps=1;
        if (i%17==0) t.dx=t.dy=0;
        check(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace caminput

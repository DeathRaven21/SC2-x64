#pragma once
#include "float_fixture.h"
namespace shapes {
struct BarCase {
    int x,y,w,h,dir;
    bool textured,adjustUV;
    float opacity,step,value;
    U color;
};
void Test(Session&,const BarCase&);

inline int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    floats::Random r{0xb25750};
    Session batch;
    for (int i=0;i<count;++i) {
        BarCase t{};
        t.x=int(r.Next()%2048)-512;
        t.y=int(r.Next()%1024)-256;
        t.w=int(r.Next()%256)+1;
        t.h=int(r.Next()%96)+1;
        t.dir=i%10<6?i%10:i%10==6?4:5;
        t.adjustUV=(i/10)%2;
        t.textured=i%10!=6 && i%43!=0;
        t.opacity=float(r.Next()%1025)/1024.f;
        t.step=5.f+float(r.Next()%52);
        t.color=r.Next();
        t.value=float(r.Next()%1501)/1000.f-.25f;
        switch ((i/10)%17) {
        case 0:t.value=0;break;
        case 1:t.value=1;break;
        case 2:t.value=.5f;break;
        case 3:t.value=-0.f;break;
        case 4:t.value=.49999997f;break;
        case 5:t.value=.50000006f;break;
        case 6:t.value=floats::FromBits(0x7fc00000u);break;
        }
        float u=r.Value(),v=r.Value(),su=r.Value(),sv=r.Value();
        batch.SetUV(u,v,su,sv);
        std::printf("case %d ",i);
        Test(batch,t);
        batch.Flush();
    }
    return 0;
}
} // namespace shapes

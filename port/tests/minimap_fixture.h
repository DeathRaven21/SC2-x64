#pragma once
#include "float_fixture.h"
#include "../include/gpg/Rect.h"
#include <cstdlib>

namespace minimap {
struct Scene {
    int width,height,screenX,screenY;
    gpg::Rect2i playable;
    gpg::Rect2f bounds;
    unsigned head;
    bool fog,observer,other,hide;
    float focus;
};
template<class Matrix,class Vertex>
void Trace(const Matrix& view,const Matrix& projection,unsigned topology,
           const Vertex* start,unsigned count,const unsigned short* indices,unsigned n) {
    if (!count) return;
    std::printf("batch %u %u %u ",topology,count,n);
    floats::Print(view);
    floats::Print(projection);
    for (unsigned i=0;i<count;++i) {
        floats::Print(start[i].position);
        std::printf("%08x ",start[i].color);
        if (count==4) floats::Print(start[i].texCoord);
    }
    for (unsigned i=0;i<n;++i) std::printf("%u ",indices[i]);
    std::puts("");
}
template<class Camera,class Draw>
int Run(int count,Draw draw) {
    floats::Random rng{0x134807};
    for (int i=0;i<count;++i) {
        int w=480+int(rng.Next()%800),h=480+int(rng.Next()%800);
        int a=int(rng.Next()%32),b=int(rng.Next()%32);
        int u=128+int(rng.Next()%280),v=128+int(rng.Next()%280);
        if (i%4==0) { w=h=1024; a=b=0; u=v=192; }
        Scene scene{w,h,1024+int(rng.Next()%640),720+int(rng.Next()%480),
                    {a,b,w-a,h-b},{122,49,float(122+u),float(49+v)},
                    rng.Next()%2,bool(i%5),i%11==10,i%13==12,i%17==16,
                    float(rng.Next()%100)-15.f};
        Camera mini,main;
        mini.SetViewport({122,49},{float(u),float(v)});
        mini.SetOrthographic(w-a*2,h-b*2,1,4096);
        mini.SetLookAt({w*.5f,2048,h*.5f},{w*.5f,0,h*.5f},{0,0,-1});
        main.SetViewport({0,0},{float(scene.screenX),float(scene.screenY)});
        if (i%2) main.SetOrthographic(u,v,.5f,8192.f);
        else main.SetFPS(float(scene.screenX)/scene.screenY);
        float x=float(rng.Next()%w),z=float(rng.Next()%h);
        float elevation=48+float(rng.Next()%640);
        main.SetLookAt({x+float(int(i%7)-3)*5,scene.focus+elevation,z+elevation*.45f},
                       {x,scene.focus,z},{0,0,-1});
        std::printf("case %d\n",i);
        draw(scene,mini,main);
    }
    return 0;
}
} // namespace minimap

#include "../targets9_fixture.h"
#include "targets.h"

static U dev[0xe4/4]{0x13a71d4};

static void Apply(const TargetCase& c) {
    Target color,cubeTarget,depth;
    color.Make(dev,0x2c,&c.color);
    cubeTarget.Make(dev,0x30,&c.cube);
    depth.Make(dev,0x34,&c.depth);
    U raw[0x2c/4]{};
    Target back{Call(0xbaada0,{0,0,0,0,0,P(surfaces)},{P(raw)})};
    back.Color(); color.Color(); cubeTarget.Cube(); depth.Depth();
    Check(!color.Invoke(4) && !depth.Invoke(3) && Call(0xb9af00,{cubeTarget.ptr})==P(&cube));
    std::printf("R%d,%d,%d,%d ",SurfaceId(reinterpret_cast<IDirect3DSurface9*>(Call(0xbab110,{color.ptr}))),
                TextureId(reinterpret_cast<IDirect3DTexture9*>(Call(0xbab120,{color.ptr}))),
                SurfaceId(reinterpret_cast<IDirect3DSurface9*>(Call(0xb9b2c0,{depth.ptr}))),
                TextureId(reinterpret_cast<IDirect3DTexture9*>(Call(0xb9b2d0,{depth.ptr}))));
    for (unsigned i=0;i<6;++i)
        std::printf("%d",SurfaceId(reinterpret_cast<IDirect3DSurface9*>(Call(0xb9af10,{cubeTarget.ptr,i}))));
    color.Invoke(2,{c.stage}); depth.Invoke(2,{c.stage+1});
    std::printf("h%d",SurfaceId(reinterpret_cast<IDirect3DSurface9*>(color.Invoke(3))));
    U colors[13]{}, faces[13]{}, empty[13]{};
    colors[4]=colors[6]=color.ptr;
    colors[8]=faces[8]=depth.ptr;
    faces[1]=cubeTarget.ptr; faces[3]=c.face;
    for (U* output : {colors,faces,empty}) Call(0xb9d3f0,{0,P(dev)},{P(output)});
    if (c.reset) {
        Call(0xbab090,{0,0,0,0,color.ptr});
        Call(0xb9ae90,{},{cubeTarget.ptr});
        Call(0xb9b270,{0,0,0,0,depth.ptr});
        color.Color(); cubeTarget.Cube(); depth.Depth();
        Check(!color.Invoke(3) && !Call(0xb9af00,{cubeTarget.ptr}));
        color.Invoke(2,{c.stage}); depth.Invoke(2,{c.stage+1});
    }
    depth.Drop(); cubeTarget.Drop(); color.Drop();
    back.Invoke(0,{0});
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    dev[0x9c/4]=P(&device);
    *reinterpret_cast<U*>(0x18f3238)=P(dev);
    Setup();
    return Run(argc>1 ? std::atoi(argv[1]) : 5000,Apply);
}

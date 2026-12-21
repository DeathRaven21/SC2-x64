#include "../targets10_fixture.h"
#include "targets.h"

static U dev[0x13c/4]{0x13a79b4};
static void Apply(const TargetCase& c) {
    Start(c);
    floats::Print(Call(0xbab130,{c.color.format})); floats::Print(Call(0xb9b310,{c.depth.format}));
    floats::Print(Call(0xbb80c0,{0,0,c.color.format})); floats::Print(Call(0xbb80e0,{0,0,backFormat}));
    Target color,cube,depth;
    color.Make(dev,0x2c,&c.color); cube.Make(dev,0x30,&c.cube); depth.Make(dev,0x34,&c.depth);
    U raw[0x30/4]{};
    Target back{Call(0xbb7e00,{0,0,0,0,0,P(textures+2)},{P(raw),P(colors+1),P(shaders+2)})};
    back.Color(); color.Color(); cube.Cube(); depth.Depth();
    Check(!color.Invoke(4) && !color.Invoke(3) && !depth.Invoke(3) && next==2);
    auto handles=[&] {
        Handles(reinterpret_cast<ID3D10Texture2D*>(Call(0xbb8090,{color.ptr})),
                reinterpret_cast<ID3D10RenderTargetView*>(Call(0xbb80a0,{color.ptr})),
                reinterpret_cast<ID3D10ShaderResourceView*>(Call(0xbb80b0,{color.ptr})),
                reinterpret_cast<ID3D10Texture2D*>(Call(0xbafbb0,{depth.ptr})),
                reinterpret_cast<ID3D10DepthStencilView*>(Call(0xbafbc0,{depth.ptr})),
                reinterpret_cast<ID3D10ShaderResourceView*>(Call(0xbafbd0,{depth.ptr})));
    };
    handles();
    color.Invoke(2,{c.stage}); depth.Invoke(2,{c.stage+1});
    U output[13]{}, face[13]{}, empty[13]{};
    output[4]=output[6]=color.ptr;
    output[8]=face[8]=depth.ptr;
    face[1]=cube.ptr; face[3]=c.face;
    for (U* p : {output,face,empty}) Call(0xbb2010,{0,P(dev)},{P(p)});
    if (c.reset) {
        Call(0xbb8020,{0,0,0,0,color.ptr}); Call(0xbafb60,{0,0,0,0,depth.ptr});
        color.Color(); depth.Depth();
        handles();
    }
    depth.Drop(); cube.Drop(); color.Drop();
    Check(!depthDrops);
    back.Invoke(0,{0});
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    dev[0xd4/4]=P(&device);
    Setup();
    return Run(argc>1 ? std::atoi(argv[1]) : 5000,Apply);
}

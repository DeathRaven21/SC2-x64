#include "../warp10_fixture.h"
#include "orig32.h"
using namespace warp10;

static void Test(ID3D10Device* device,U n) {
    SystemLibrary lib("d3dx10.dll");
    auto create=lib.Get<CreateEffectFromMemory10>("D3DX10CreateEffectFromMemory");
    Owned<ID3D10Effect> layouts;
    Verify(create(reinterpret_cast<void*>(0x151e138),0x1e6d,nullptr,nullptr,nullptr,0x800,0,device,
                  nullptr,nullptr,&layouts.p,nullptr),"compile layout effect");
    U dev[0x13c/4]{0x13a79b4};
    dev[0x4c/4]=P(reinterpret_cast<void*>(create));
    dev[0xd4/4]=P(device);
    dev[0xd8/4]=P(layouts.p);
    Call(0xbb35b0,{P(dev)});
    for (U i=0;i<19;++i) {
        U ref[2]{};
        Require(Call(0xbb1200,{0,P(dev)},{P(ref),i})==P(ref) && ref[0],"get format");
        auto* v=reinterpret_cast<U*>(ref[0]);
        Layout(v[1],v[6]!=0,reinterpret_cast<const U*>(v[3]),(v[4]-v[3])/4);
        Call(0x432e60,{0,P(ref)});
    }
    Render(device,n,[&](auto* target,U w,U h,auto* shader) {
        Call(0xbb3820,{P(target),P(dev)},{w,h,P(shader)});
    });
    reinterpret_cast<ID3D10Effect*>(dev[0xdc/4])->Release();
    reinterpret_cast<ID3D10Buffer*>(dev[0xe4/4])->Release();
    reinterpret_cast<ID3D10InputLayout*>(dev[0xe8/4])->Release();
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc,argv,Test);
}

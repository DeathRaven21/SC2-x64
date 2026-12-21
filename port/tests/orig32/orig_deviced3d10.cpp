#include "../deviced3d10_fixture.h"
#include "display_fixture.h"
using namespace device10;
using namespace display32;

#include "renderer_calls.h"

static void Apply(const DeviceContext& input) {
    Context32 c{};
    c.Init(input.api); c.adapter=input.adapter;
    c.heads.Allocate(input.HeadCount());
    for (U i=0;i<c.heads.size();++i) {
        auto& h=c.heads.first[i];
        h.Init(input.heads[i]); h.Extra(input.heads[i]);
    }
    U dev[0x13c/4]{};
    Check(Call(0xbafda0,{},{P(dev)})==P(dev) && *dev==0x13a79b4);
    Call(0xbb0090,{},{P(dev),P(&c)});
    Check(Call(0xbb0580,{0,P(dev)})==P(dev+0x64/4));
    Check(dev[0x68/4]==dev[0x6c/4]);
    Check(!Call(0xbb05a0,{0,P(dev)}));
    Call(0xbb05b0,{0,P(dev)});
    Call(0xbb1e60,{0,P(dev)},{P(&c)});
    Call(0xbb1e70,{0,P(dev)});
    Check(Call(0xbb0590,{0,P(dev)})==P(dev+0x74/4));
    DumpContext(*reinterpret_cast<Context32*>(dev+0x74/4));
    U sp[2]{};
    Check(Call(0xbb05f0,{0,P(dev)},{P(sp)})==P(sp));
    if (!error) {
        Check(dev[0xd4/4]==P(&d10) && sp[0] && *reinterpret_cast<U*>(sp[1]+4)==2);
        CheckRendererCalls(dev,true,heads-1);
        U head=Call(0xbb05d0,{0,P(dev)},{heads-1});
        Check(head && head==Call(0xbb05e0,{0,P(dev)},{heads-1}));
        Call(0xbb2010,{0,P(dev)},{head});
        Call(0xbb1eb0,{0,P(dev)},{quality});
    } else Check(!dev[0xd4/4] && !sp[0] && !sp[1]);
    if (scenario&1) Call(0xbaff00,{P(sp)});
    c.Destroy();
    Call(0xbafee0,{0,P(dev)},{0});
    if (!(scenario&1)) Call(0xbaff00,{P(sp)});
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5360,reinterpret_cast<void*>(builtin10::Load));
    SetImport(0x10c54c8,reinterpret_cast<void*>(Lookup));
    SetImport(0x10c54c4,reinterpret_cast<void*>(Unload));
    SetImport(0x10c58dc,reinterpret_cast<void*>(Cursor));
    return device10::Run(argc>1 ? std::atoi(argv[1]) : 2000,Apply);
}

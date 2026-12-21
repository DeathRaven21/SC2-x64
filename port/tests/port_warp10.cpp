#include "warp10_fixture.h"
using namespace warp10;

static void Test(ID3D10Device* device,U n) {
    RuntimeD3D10 runtime;
    Require(runtime.Load(),"load D3D10 runtime");
    BuiltinEffects10 effects;
    Require(effects.Initialize(device,runtime.effects),"create built-in effects");
    for (U i=0;i<VertexFormat::Count;++i) {
        auto format=std::static_pointer_cast<VertexFormatD3D10>(GetVertexFormat10(device,effects.Layouts(),i));
        Layout(format->Type(),format->Native()!=nullptr,format->Strides().data(),format->Strides().size());
    }
    ImageTransfer10 transfer{device,runtime.decode,runtime.images,effects.Blit()};
    Render(device,n,[&](auto* target,U w,U h,auto* shader) {
        transfer.DrawBlit(target,w,h,shader);
    });
}
int main(int argc,char** argv) { return Run(argc,argv,Test); }

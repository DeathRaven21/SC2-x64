#include "mauitextures_native.h"
#include "mauibitmaplua_fixture.h"
#include "../src/moho/MauiBitmap.h"
#include "../src/moho/MauiBitmapLua.h"

namespace mauitest {
using namespace Moho;
struct Native : maui64::TextureState {
    Native() { MAUI_RegisterBitmapMethods(vm.Get(),&cache); }
    void Trace() {
        auto& c=dynamic_cast<CMauiBitmap&>(*root->mChildren.front());
        std::printf(" %d %08x %08x/%08x/%08x/%08x %d%d%d%d%d %s",c.mFrame,Bits(c.mFrameTime),
            Bits(c.mUV.x0),Bits(c.mUV.y0),Bits(c.mUV.x1),Bits(c.mUV.y1),
            c.mTiled,c.mAlphaHitTest,c.mPlaying,c.mLoop,c.mOverride,c.mTechnique.c_str());
        for (int i:c.mPattern) std::printf(" %d",i);
        for (const auto& frame:c.mTextures) {
            auto* solid=dynamic_cast<CD3DSolidBatchTexture*>(frame.batch.get());
            auto& t=*frame.batch;
            std::printf(" %u/%u/%u/%08x",t.width,t.height,t.border,solid?solid->Color():0);
        }
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }

#include "mauitext_native.h"
#include "mauifloattext_fixture.h"
#include "../src/moho/MauiFloatText.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraImpl.h"

namespace mauitest {
struct Native : TextRoot {
    CMauiFloatText* label=nullptr;
    Native() { MAUI_RegisterFloatTextMethods(vm.Get()); }
    void Open(Style style) {
        label=&dynamic_cast<CMauiFloatText&>(View());
        label->mCenterX=style.i&2;
        label->mCenterY=style.i&8;
        RenderText(style);
        geometry.Word(Bits(label->mFont->Metrics().internalLeading));
        Trace();
    }
    void Trace() {
        auto& t=*label;
        for (float v:{t.mElapsed,t.mPosition.x,t.mPosition.y,t.mPosition.z,t.mVelocity.x,t.mVelocity.y,
                      t.mScreenLeft,t.mScreenRight,t.mScreenTop,t.mScreenBottom,t.mScreenWidth,
                      t.mScreenHeight,t.mDuration,t.mXMin,t.mXMax}) std::printf("%08x ",Bits(v));
        std::printf("%x %x %x %x ",Bits(t.mAlpha),t.mColor,t.mNeedsFrameUpdate,t.mDestroyed);
    }
    void Step(float seconds) {
        label->OnFrame(seconds);
        Trace();
        Target renderer;
        if (!label->mDestroyed) label->Draw(renderer,0);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    using namespace Moho;
    {
        mauitest::TextRoot host;
        host.Run("root={} bare={}");
        host.Build();
        auto& t=host.owner.Create<CMauiFloatText>(host.Global("bare"),host.root);
        mauitest::Check(!t.mFont && t.mTextColor==~0u && t.mElapsed==0);
        t.mTextColor=0x11223344;
        t.mDropShadow=t.mClipToWidth=true;
        mauitest::Target renderer;
        t.Draw(renderer,0);
        host.End();
    }
    CameraImpl camera(512,512);
    camera.SetViewport({2,6},{900,540});
    camera.View().SetOrthographic(160,90,1,512);
    camera.View().SetLookAt({71,43,89},{64,0,64},{0,1,0});
    auto& cameras=CameraList::Get();
    cameras.Add(camera);
    int result=mauitest::FloatCases<mauitest::Native>(argc,argv);
    cameras.Remove(camera);
    return result;
}

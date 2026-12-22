#include "econ_text_native.h"
#include "econlabel_fixture.h"

namespace mauitest {
struct Native : maui64::State,IUIManager {
    MauiControlLua owner{vm.Get()};
    CD3DFont::Cache fonts{MakeFonts()};
    draw::EconomyOverlay overlay;
    UserUnit unit;
    CMauiFloatText* label=nullptr;
    void Begin(const Label& v) {
        MAUI_RegisterTextMethods(vm.Get());
        MAUI_RegisterFloatTextMethods(vm.Get());
        mState=vm.Get();
        overlay.fonts=&fonts;
        Run("root={}");
        if (!v.HasFrames()) return;
        std::shared_ptr<CMauiFrame> frame;
        if (v.HasRoot()) frame=std::make_shared<CMauiFrame>(Global("root"));
        mFrames.InsertRange(mFrames.end(),&frame,&frame+1);
    }
    void Add(const Label& v) {
        unit.mPosition={v.x,v.y,v.z};
        using S=draw::EconomyOverlaySettings;
        S::point=v.point;S::velocity=v.velocity;S::duration=v.duration;
        overlay.AddText(*this,v.text,unit,{v.dx,v.dy,v.dz},v.color);
        Check(!lua_gettop(vm.Get()));
        if (!Frame(0)) { Check(overlay.labels.entries.empty());return; }
        Check(overlay.labels.entries.size()==1);
        auto& e=overlay.labels.Get(&unit);
        Check(e.unit==&unit && e.label && e.label!=label);
        label=e.label;
        Check(e.duration==v.duration && e.elapsed==0 && label->mText==v.text);
        Check(econfont::height==int(v.point) && econfont::family=="Courier New");
        Trace();
    }
    void Trace() {
        auto& t=*label;
        std::printf(" %s %x %x ",t.mText.c_str(),t.mTextColor,t.mDropShadow);
        for (float v:{t.mElapsed,t.mPosition.x,t.mPosition.y,t.mPosition.z,t.mVelocity.x,t.mVelocity.y,
                      t.mScreenLeft,t.mScreenRight,t.mScreenTop,t.mScreenBottom,t.mScreenWidth,
                      t.mScreenHeight,t.mDuration,t.mXMin,t.mXMax}) std::printf("%08x ",Bits(v));
        std::printf("%x %x %x %x ",Bits(t.mAlpha),t.mColor,t.mNeedsFrameUpdate,t.mDestroyed);
    }
    void Step(float seconds) {
        if (!label->mDestroyed) label->OnFrame(seconds);
        Trace();
    }
    void End() {
        if (Frame(0)) Frame(0)->Destroy();
        mFrames.clear();
        owner.Collect();
        overlay.labels.Clear();
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    using namespace mauitest;
    return WithCamera([&] { return LabelCases<Native>(argc,argv); });
}

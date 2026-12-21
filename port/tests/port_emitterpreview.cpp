#include "../src/moho/EmitterEditor.h"
#include "../src/moho/Unit.h"
#include "emitterpreview_fixture.h"

namespace emitterpreview {
using namespace Moho;
struct Panels : CurvePanelHost {
    Handle CreateCurvePanel(WCurveEditorPanel&,Handle,const wchar_t*) override { return 0; }
    void DestroyCurvePanel(Handle) override {}
    void CreateCurve(WCurveEditor&,Handle,int,const wchar_t*) override {}
    Handle CurveWindow(WCurveEditor&) override { return 0; }
    void ShowCurve(WCurveEditor&) override {}
    void CaptureCurveMouse(WCurveEditor&,bool) override { std::abort(); }
    void CurveChanged(WCurveEditor&,int) override { std::abort(); }
    void RefreshCurve(WCurveEditor& e) override {
        for (U i=0;i<curves.size();++i)
            if (curves[i]==&e) { Refreshed(i);return; }
        std::abort();
    }
    std::vector<WCurveEditor*> curves;
    void DestroyCurve(WCurveEditor&) override {}
    Handle CreateLabel(Handle,int,const wchar_t*,int,const wchar_t*) override { return 0; }
    Handle CreateText(Handle,int id,const wchar_t*,int,const wchar_t*) override { return U(id); }
    void SetText(Handle h,const wchar_t* value) override { Field(U(h),value); }
    Handle CreateBoxSizer(int) override { return 0; }
    void AddSizer(Handle,Handle,int,int,int) override {}
    void AddWindow(Handle,Handle,int,int,int) override {}
    void AddSpacer(Handle,WindowSize,int,int,int) override {}
    void SetSizer(Handle,Handle,bool) override {}
    void SetAutoLayout(Handle,bool) override {}
};

struct Driver final : EmitterPreviewHost,IEffectManager {
    struct Item final : IEffect {
        Trial* t=nullptr;
        void SetParameter(U i,float value) override {
            emitterpreview::Parameter(i,value);
            if (i==3) t->tick=value;
        }
        float Parameter(U i) const override { return t->Get(i); }
        void SetTexture(U i,const char* value) override { emitterpreview::Texture(i,value); }
        void SetCurve(U i,const SEfxCurve& c) override {
            emitterpreview::Curve(i,U(c.mKeys.size()),c.mMaximum.x);
            for (auto& k:c.mKeys) Show({k.x,k.y,k.z});
        }
    } item;
    Trial& t;
    Sim sim;
    Unit unit;
    Panels panels;
    EmitterPreview preview{*this,sim};
    static void Setup() {}
    static void Finish() {}
    explicit Driver(Trial& value) : t(value) {
        sim.mEffects=this;
        item.t=&t;
        preview.mPosition={t.position[0],t.position[1],t.position[2]};
        preview.mBone=t.bone;
        preview.mBlueprint=t.blueprint;
        preview.mLoading=t.paused;
        if (t.attached) preview.mUnit.Set(&unit);
        if (t.active) preview.mEffect.Set(&item);
        preview.mLifetime=0x18c;preview.mRepeatTime=t.k%17==6?0:0x190;
        preview.mFrameCount=0x1a0;preview.mStripCount=0x1a4;
        preview.mSortOrder=0x1a8;preview.mLODCutoff=0x1ac;
        preview.mPlaying=0x1b0;preview.mSlider=0x1b4;preview.mBlend=0x1b8;
        preview.mOptions=0x24c;preview.mLOD=0x250;
        for (U i=0;i<3;++i) preview.mTextures[i]=t.textures[i];
        for (U i=0;i<t.panels;++i) {
            auto p=std::make_unique<WCurveEditorPanel>(panels,0,0x25d+i,1,-2,3,2.f*i,.03125f);
            panels.curves.push_back(&p->Editor());
            preview.mPanels.push_back(std::move(p));
        }
    }
    IEffect* CreateAtPosition(const gpg::Vector3& p,const char* name,int army,bool flag) override {
        float point[]{p.x,p.y,p.z};
        return t.Create(name,army,flag,0,point)?&item:nullptr;
    }
    IEffect* CreateAttached(Entity& e,int bone,const char* name,int army,bool flag) override {
        Check(&e==static_cast<Entity*>(&unit));
        return t.Create(name,army,flag,bone,nullptr)?&item:nullptr;
    }
    IEffect* CreateDetached(Entity&,int,const char*,int,bool) override { std::abort(); }
    void Destroy(IEffect&) override { std::abort(); }
    std::wstring GetText(Handle h) override { return t.Number(U(h)); }
    int GetSelection(Handle h) override { Check(h==0x1b8);return t.Blend(); }
    bool MenuChecked(Handle h,int id) override { return t.Option(U(h),id); }
    bool GetCheckBox(Handle h) override { Check(h==0x1b0);return t.Play(); }
    int GetSlider(Handle h) override { Check(h==0x1b4);return t.Scroll(); }
    void SetSlider(Handle h,int value) override { Check(h==0x1b4);Slider(value); }
    void SetSliderRange(Handle h,int low,int high) override { Check(h==0x1b4);Range(low,high); }
    void Apply(bool update) {
        if (update) preview.OnChange();
        else preview.Apply();
        State(preview.mRepeat,preview.mEffect.Get()!=nullptr);
    }
    void Play() { preview.OnPlay(); }
    void Scroll() { preview.OnScroll(); }
    void Tick() { preview.UpdateSlider(); }
    void Expire() { preview.mEffect.Set(nullptr); }
};
} // namespace emitterpreview
int main(int argc,char** argv) { return emitterpreview::Cases<emitterpreview::Driver>(argc,argv); }

#include "../src/moho/EmitterEditor.h"
#include "../src/moho/Unit.h"
#include "../src/moho/EffectBlueprint.h"
#include "../src/moho/GameRules.h"
#include "gpg/MemBufferStream.h"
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
    void CurveChanged(WCurveEditor&,int id) override { Changed(id); }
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

struct Export final : gpg::MemBufferStream {
    Export() : gpg::MemBufferStream(16) {}
    ~Export() override { Output(std::string(mWriteStart,mWritePos)); }
    bool VirtClose(Mode mode) override { Close(mode);return true; }
};

struct Driver final : EmitterPreviewHost,IEffectManager,RRuleGameRules {
    REmitterBlueprint bp;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    REffectBlueprint* FindEffect(const RResId& id) override {
        U mask=t.Lookup(id.mName.c_str());
        bp.mHighFidelity=(mask&4)!=0;
        bp.mMedFidelity=(mask&2)!=0;
        bp.mLowFidelity=(mask&1)!=0;
        return mask==8?nullptr:&bp;
    }
    struct Item final : IEffect {
        Trial* t=nullptr;
        std::string names[3];
        SEfxCurve input[4];
        const std::string* TextureName(U i) const override { std::printf(" n%u",i);return names+i; }
        SEfxCurve* Curve(U i) override { std::printf(" c%u",i);return input+i; }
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
        sim.mRules=this;
        item.t=&t;
        preview.mPosition={t.position[0],t.position[1],t.position[2]};
        preview.mBone=t.bone;
        preview.mBlueprint=t.blueprint;
        preview.mLoading=t.paused;
        if (t.attached) preview.mUnit.Set(&unit);
        if (t.active) preview.mEffect.Set(&item);
        preview.mLifetime=0x18c;preview.mRepeatTime=!t.fill && t.k%17==6?0:0x190;
        preview.mFrameCount=0x1a0;preview.mStripCount=0x1a4;
        preview.mSortOrder=0x1a8;preview.mLODCutoff=0x1ac;
        preview.mPlaying=0x1b0;preview.mSlider=0x1b4;preview.mBlend=0x1b8;
        preview.mOptions=0x24c;preview.mLOD=0x250;
        preview.mFidelity=0x1bc;
        for (U i=0;i<3;++i) {
            preview.mTextures[i]=t.textures[i];
            preview.mTextureLabels[i]=0x1c0+4*i;
            item.names[i]=t.image[i];
        }
        for (U i=0;i<t.panels;++i) {
            auto p=std::make_unique<WCurveEditorPanel>(panels,0,0x25d+i,1,-2,3,2.f*i,.03125f);
            const auto& meta=EmitterCurves[t.Definition(i)];
            p->Editor().SetLabel(meta.label);
            p->Editor().SetName(meta.name);
            auto& src=item.input[i];
            src.mMinimum={0,-2};
            src.mMaximum={1,3};
            for (U j=0;j<t.Count(i);++j) {
                auto q=t.Sample(i,j);
                gpg::Vector3 key{q.x,q.y,q.z};
                src.mKeys.InsertRange(src.mKeys.end(),&key,&key+1);
            }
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
    int GetSelection(Handle h) override { return h==0x1bc?t.Fidelity():t.Blend(); }
    void SetLabel(Handle h,const wchar_t* value) override { Check(preview.mLoading);Field(U(h),value); }
    void SetText(Handle h,const wchar_t* value) override { Check(preview.mLoading);Field(U(h),value); }
    void SetSelection(Handle h,int v) override { Choice(U(h),v); }
    void CheckMenu(Handle h,int id,bool v) override { CheckedItem(U(h),id,v); }
    std::unique_ptr<gpg::Stream> OpenWrite(const char* path) override {
        if (!t.Open(path)) return {};
        return std::make_unique<Export>();
    }
    void Populate() {
        preview.Populate();
        std::printf(" L%u",U(preview.mLoading));
        for (auto& p:preview.mPanels) {
            auto& e=p->Editor();
            std::printf(" [%u]",e.mSelection);Show(e.mMinimum.y);Show(e.mMaximum.y);
            Show(e.mMaximum.x);
            for (auto q:e.mCurve.mKeys) Show({q.x,q.y,q.z});
        }
    }
    void Write() { preview.Write(t.path,t.newId); }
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

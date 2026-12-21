#include "../src/moho/CurveEditor.h"
#include "curvepanel_fixture.h"

namespace curvepanel {
using namespace Moho;
struct Driver final : CurvePanelHost {
    U last=0;
    WCurveEditorPanel* panel=nullptr;
    std::unique_ptr<WCurveEditorPanel> owner;
    static void Setup() {}
    explicit Driver(const Trial& t) {
        owner=std::make_unique<WCurveEditorPanel>(*this,77,t.id,t.range,t.lo,t.hi,t.value,t.spread);
        Check(panel==owner.get() && panel->Window()==1);
    }
    Handle CreateCurvePanel(WCurveEditorPanel& p,Handle parent,const wchar_t* name) override {
        panel=&p;
        Widget(++last,U(parent),-1,name);
        return last;
    }
    void DestroyCurvePanel(Handle h) override { Check(h==1);Event('D'); }
    void CreateCurve(WCurveEditor&,Handle parent,int id,const wchar_t* name) override {
        Widget(++last,U(parent),id,name);
    }
    Handle CurveWindow(WCurveEditor&) override { return 2; }
    void ShowCurve(WCurveEditor&) override { Event('S'); }
    void CaptureCurveMouse(WCurveEditor&,bool) override { std::abort(); }
    void CurveChanged(WCurveEditor&,int id) override { Changed(id); }
    void RefreshCurve(WCurveEditor&) override { Event('F'); }
    void DestroyCurve(WCurveEditor&) override { Event('X'); }
    Handle CreateLabel(Handle parent,int id,const wchar_t* text,int style,const wchar_t* name) override {
        Widget(++last,U(parent),id,name,text,style);
        return last;
    }
    Handle CreateText(Handle parent,int id,const wchar_t* text,int style,const wchar_t* name) override {
        Widget(++last,U(parent),id,name,text,style);
        Edit(id,text); // text notifications during construction propagate without edits
        return last;
    }
    void SetText(Handle h,const wchar_t* v) override { Set(U(h),v); }
    Handle CreateBoxSizer(int orientation) override { Sizer(++last,orientation);return last; }
    void AddSizer(Handle h,Handle c,int p,int f,int b) override { Add('Z',U(h),U(c),p,f,b); }
    void AddWindow(Handle h,Handle c,int p,int f,int b) override { Add('W',U(h),U(c),p,f,b); }
    void AddSpacer(Handle h,WindowSize s,int p,int f,int b) override {
        Add('P',U(h),U(s.width*1000+s.height),p,f,b);
    }
    void SetSizer(Handle h,Handle s,bool old) override { Add('A',U(h),U(s),old,0,0); }
    void SetAutoLayout(Handle h,bool value) override { Check(h==1 && value);Event('L'); }

    void Record() {
        auto& e=panel->Editor();
        Mark(e.mSelection,U(e.mCurve.mKeys.size()),e.mMinimum.y,e.mMaximum.y);
        for (auto k:e.mCurve.mKeys) Show({k.x,k.y,k.z});
    }
    void Edit(int id,const wchar_t* text) {
        bool skip=false;
        panel->OnText(id,text,skip);
        Check(skip);Event('K');
    }
    void First() { panel->Editor().SelectFirst(); }
    void Update() { panel->UpdateFields(); }
    void SetCurve(const Trial& t) {
        SEfxCurve source;
        source.mMinimum={0,t.lo};source.mMaximum={t.range,t.hi};
        for (U i=0;i<t.count;++i) {
            auto k=t.keys[i];
            source.Insert({k.x,k.y,k.z});
        }
        panel->SetCurve(source);
    }
};
} // namespace curvepanel
int main(int argc,char** argv) { return curvepanel::Cases<curvepanel::Driver>(argc,argv); }

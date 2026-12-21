#include "../src/moho/CurveEditor.h"
#include "curvepaint_fixture.h"

namespace curvepaint {
using namespace Moho;
struct Driver final : CurveEditorHost,CurveEditorDC {
    const Trial& trial;
    WCurveEditor editor;
    static void Setup() {}
    explicit Driver(const Trial& t) : trial(t),editor(*this,0,0,1,0,1,0,0) {
        editor.mMinimum={t.minimum[0],t.minimum[1]};
        editor.mMaximum={t.maximum[0],t.maximum[1]};
        editor.mSelection=t.selected;
        editor.SetLabel(t.label);
        editor.mCurve.mKeys.ResetStorage();
        for (U i=0;i<t.count;++i) {
            auto k=t.keys[i];
            editor.mCurve.Insert({k.x,k.y,k.z});
        }
    }
    void CreateCurve(WCurveEditor&,Handle,int,const wchar_t*) override {}
    void ShowCurve(WCurveEditor&) override {}
    void CaptureCurveMouse(WCurveEditor&,bool) override { std::abort(); }
    void CurveChanged(WCurveEditor&,int) override { std::abort(); }
    void RefreshCurve(WCurveEditor&) override { std::abort(); }
    void DestroyCurve(WCurveEditor&) override {}
    WindowSize Size() override { return {trial.width,trial.height}; }
    void SetPen(CurveEditorDC::Pen p) override { curvepaint::Pen(p==CurveEditorDC::Pen::Cyan); }
    void Polygon(const std::array<WindowPoint,6>& points,int fill) override {
        curvepaint::Polygon(fill);
        for (auto p:points) XY(p.x,p.y);
    }
    void Line(WindowPoint a,WindowPoint b) override { Segment(a.x,a.y,b.x,b.y); }
    void Rectangle(WindowRect r) override { Rect(r.x,r.y,r.width,r.height); }
    void SetSystemFont(int id) override { Font(id); }
    WindowSize ControlTextExtent(const wchar_t* text) override {
        auto m=Measure(text);
        return {m.x,m.y};
    }
    void Text(const wchar_t* s,WindowPoint p) override { Label(s,p.x,p.y); }
    void Paint() {
        editor.OnPaint(*this);
        Show(editor.mScale.x);Show(editor.mScale.y);
    }
};
} // namespace curvepaint
int main(int argc,char** argv) { return curvepaint::Cases<curvepaint::Driver>(argc,argv); }

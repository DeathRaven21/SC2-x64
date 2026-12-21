#include "../src/moho/CurveEditor.h"
#include "gpg/MemBufferStream.h"
#include "gpg/TextIO.h"
#include "curvecontrol_fixture.h"

namespace curvecontrol {
using namespace Moho;
struct Driver : CurveEditorHost {
    static void Setup() {}
    static void Finish() {}
    static Definition Describe(U index) {
        auto& d=EmitterCurves[index];
        return {d.name,d.group,d.label,d.minimum,d.maximum,d.value,d.spread,d.alwaysWrite};
    }
    WCurveEditor editor;
    Driver(int id,float range,const Definition& def)
        : editor(*this,77,id,range,def.minimum,def.maximum,def.value,def.spread) {}
    void CreateCurve(WCurveEditor&,Handle parent,int id,const wchar_t* name) override {
        Check(parent==77);Created(id,name);
    }
    void ShowCurve(WCurveEditor&) override { Event('S'); }
    void CaptureCurveMouse(WCurveEditor&,bool capture) override { Event(capture?'C':'R'); }
    void CurveChanged(WCurveEditor&,int id) override { Changed(id); }
    void RefreshCurve(WCurveEditor&) override { Event('F'); }
    void DestroyCurve(WCurveEditor&) override { Event('D'); }
    void Name(const wchar_t* label,const wchar_t* name) {
        editor.SetLabel(label);
        editor.SetName(name);
        Text(editor.Label().c_str());Text(editor.Name().c_str());
    }
    void Size(int w,int h) { editor.SetClientSize({w,h}); }
    void Mouse(Input kind,int x,int y,bool control,bool alt,int rotation) {
        editor.OnMouse({WCurveEditor::Input(unsigned(kind)-1),{x,y},control,alt,rotation});
    }
    void Replace(Key key) { editor.SetSelected({key.x,key.y,key.z}); }
    void Range(float range) { editor.SetRange(range); }
    void Record() {
        auto& c=editor.mCurve;
        State(editor.mSelection,U(editor.mDrag),editor.mCaptured,editor.mLast.x,editor.mLast.y,
              U(c.mKeys.size()));
        for (auto p:{c.mMinimum,c.mMaximum,editor.mScale,editor.mMinimum,editor.mMaximum}) {
            Show(p.x);Show(p.y);
        }
        for (auto k:c.mKeys) Show({k.x,k.y,k.z});
        for (auto line:{WCurveEditor::Line::Upper,WCurveEditor::Line::Center,WCurveEditor::Line::Lower}) {
            auto point=editor.ToClient(editor.Selected(),line);
            std::printf(" %d,%d",point.x,point.y);
        }
    }
    void Write(U mode) {
        gpg::MemBufferStream stream(16);
        gpg::TextWriter writer(&stream);
        writer.mMode=int(mode);
        editor.Write(writer);
        Output(std::string(stream.mWriteStart,std::size_t(stream.mWritePos-stream.mWriteStart)));
    }
};
} // namespace curvecontrol
int main(int argc,char** argv) { return curvecontrol::Cases<curvecontrol::Driver>(argc,argv); }

#include "worldclick_native.h"
#include "viewgestures_fixture.h"
#include "../src/moho/WorldViewGestures.h"
#include "../src/moho/WorldViewPad.h"

namespace viewgestures {
using namespace Moho;
struct Probe {
    UserWorldInput& input;
    WorldViewGestures gestures{input};
    WorldViewPanel panel;
    ui::Scene scene;
    bool current=false;
    explicit Probe(UserWorldInput& d) : input(d) {
        input.pad.command=[](const char* s) { std::printf(" [%s]",s); };
        input.selection.capturePointer=[](bool on) { if (!on) std::printf(" X"); };
    }
    void Begin(Plan p) {
        current=p.Bit(0);
        panel.enabled=p.Bit(1);
        panel.scene=p.Bit(2)?&scene:nullptr;
        scene.active=p.Bit(3);scene.visible=p.Bit(4);
        panel.visible=p.Bit(5);
        panel.events={};
        if (p.Bit(6)) panel.events.hide=[this](ui::Scene& s) { Check(&s==&scene);std::printf(" -"); };
        if (p.Bit(7)) panel.events.show=[this](ui::Scene& s) { Check(&s==&scene);std::printf(" +"); };
        auto& s=input.stick;
        s.waitLeft=p.Bit(2);s.waitRight=p.Bit(3);
        s.leftX=p.Axis(0);s.leftY=p.Axis(1);s.turnX=p.Axis(2);
        s.turnY=p.Axis(3);s.rightY=p.Axis(4);s.zoom=p.Axis(5);
        input.Services().dragging=true;
        input.Services().anchorMode=1;
        input.areaSelection=true;
        input.pad.areaMode=1;
        WorldViewPad::held=2;
        if (p.Bit(4)) {
            MauiEvent e;
            e.type=MET_ButtonPress;e.keyCode=1;
            input.BeginSelection(e,{});
        }
    }
    void Pause(bool v) { WorldViewGestures::Pause(current?&gestures:nullptr,v); }
    void Cancel() { gestures.Cancel(); }
    void Start() { gestures.Show(panel); }
    void Hide() { gestures.Hide(panel); }
    void Toggle(bool v) { panel.Show(v); }
    void Active(bool v) { panel.events.SetActive(scene,v); }
    void Trace() {
        auto& s=input.stick;
        auto& form=input.Services();
        Dump(s.leftX,s.leftY,s.turnX,s.turnY,s.rightY,s.zoom,s.waitLeft,s.waitRight,
             input.SelectionDrag(),form.dragging,form.anchorMode,panel.visible,scene.visible,scene.active,
             input.areaSelection,input.pad.areaMode,WorldViewPad::held);
    }
    void End() { Check(!input.SelectionDrag()); }
};
} // namespace viewgestures

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::clickUnits,[](auto rules,unsigned n) {
        worldselect::Data grids;
        grids.Apply(0);
        worldselect::Click d(grids,rules);
        viewgestures::Probe probe(d.input);
        viewgestures::Run(probe,n);
    });
}

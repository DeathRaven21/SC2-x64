#include "objectivepanel_native.h"
#include "objectivedetail_fixture.h"
#include "../src/moho/MauiEvent.h"

namespace objectivedetail {
struct Native : objectivepanel::Native {
    ui::ObjectiveResearch research;
    ui::Element buttons[5];
    explicit Native(U i) : objectivepanel::Native(i) {
        host.researchActive=i%3==0;
        host.tooltipBlocked=i%5==0;
        host.openResearch=Open;
        host.research=&research;
        research.hasArmy=[i] { return i%7!=3 && i%11!=4; };
        research.selectCategory=Category;
        research.rebuild=[&](bool force) { Built(research.group,force); };
        research.id=Id;
        research.focus=[&](ui::Element& e) { Focus(int(&e-buttons)); };
        for (int k=0;k<5;++k) {
            auto& e=buttons[k];
            e.userData=int(ids[k]);
            e.kind=k!=0?ui::Kind::Button:ui::Kind::Image;
            research.controls.push_back(&e);
        }
        host.closeResearch=ClosePanel;
        host.refreshButton=[&](ui::Element& e) {
            if (&e!=controls+Arrow) Refresh(int(&e-controls),e.enabled);
        };
        for (auto& c:controls) c.enabled=true;
    }
    void Allow() { host.tooltipBlocked=false; }
    void Event(int action,int index,int button) {
        MauiEvent event;
        event.keyCode=button;
        Check(panel.Dispatch(ui::ObjectiveAction(action),event,controls+index));
    }
    void Dump() {
        objectivepanel::Native::Dump();
        U mask=controls[Zoom].enabled,dirty=0;
        for (int j=0;j<4;++j) {
            mask=2*mask+controls[Button+j].enabled;
            dirty=2*dirty+hud.dirty[j];
        }
        for (int j=0;j<3;++j) mask=2*mask+controls[Row+j].enabled;
        Flags(mask,dirty,panel.researchCount,panel.selectedResearch);
    }
};
} // namespace objectivedetail
int main(int argc,char** argv) { return objectivedetail::Test<objectivedetail::Native>(argc,argv); }
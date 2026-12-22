#include "camera_region_native.h"
#include "objectivezoom_fixture.h"
#include "../src/moho/ObjectivePanel.h"

namespace objectivezoom {
using namespace Moho;
struct Native : camregion::Native {
    ui::ObjectiveHud hud;
    ui::ObjectivePanelHost host;
    ui::ObjectivePanel panel{hud,host};
    ui::Element button;
    Native() {
        hud.Register(state.Get());
        host.lua=state.Get();
        host.cameras=&list;
    }
    void Begin() {
        Check(hud.items.size()==1);
        panel.slots[0]=hud.items[0].get();
    }
    void Select(int j,int i) {
        host.worldCamera=(i&1)?c:nullptr;
        host.cameras=(i&1)?nullptr:&list;
        panel.selected=(j==1 && i%13==0)?-1:0;
        if (j==0) panel.MoveTo(panel.slots[0]);
        else if (j==1) panel.MoveToSelected();
        else {
            button.enabled=j!=2 || i%3!=0;
            if (j==3) panel.MoveTo(panel.slots[0]);
            else Check(panel.RequestMoveTo(&button,j==4 && i%5==0?2:1));
        }
        std::printf(" %d",panel.slots[0]->index);
    }
    void Finish() {
        camregion::Native::Finish();
        panel.slots={};
        hud.Clear();
    }
};
} // namespace objectivezoom
int main(int argc,char** argv) { return objectivezoom::Run<objectivezoom::Native>(argc,argv); }
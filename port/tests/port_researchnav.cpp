#include "../src/moho/ResearchNavigation.h"
#include "researchnav_fixture.h"

namespace researchnav {
using namespace Moho;
struct Native {
    ui::Scene tree;
    ui::Element root,e[5],group,tabs[3];
    ui::ResearchNavigation nav;
    explicit Native(int i) {
        for (int j=0;j<5;++j) {
            e[j].kind=ui::Kind::Button;
            e[j].rect={dx[j],dy[j],dx[j]+24,dy[j]+24};
            if (!(i&8)) e[j].SetParent(&root);
            e[j].userData=j;
        }
        e[0].name="tech_controller";
        if (i&2) e[0].kind=ui::Kind::Image;
        e[0].enabled=!(i&4);
        group.kind=ui::Kind::RadioGroup;
        group.name="rg_unit_type";
        group.radioSelection=i%3-1;
        if (!(i&16)) tree.AddLayer(group);
        for (int k=0;k<3;++k) {
            tabs[k].kind=ui::Kind::Toggle;
            tabs[k].selectionIndex=k;
            tabs[k].SetParent(&group);
        }
        nav.tree=&tree;
        nav.controller=i&32;
        nav.focused=i&64?&group:nullptr;
        nav.open=i&128;
        nav.LeftDown(i&2);
        nav.RightDown(i&1);
        nav.Dirty(i&4);
        nav.radio.dispatch=[](ui::Element& item,const MauiEvent&){
            Tab(item.selectionIndex);
            return true;
        };
        nav.close=Close;
        nav.pause=Pause;
        nav.purchase=[](ui::Element& src){Sound(Buy(src.name.c_str())?"ok":"miss");};
        nav.rebuild=Rebuild;
        nav.tooltip=Tooltip;
        nav.switchFaction=[](bool f){if (f) Next();else Previous();};
        nav.focus=[](ui::Element* item){Direction(item?item->userData:-1);};
    }
    bool Faction(bool f,int key) { return nav.Faction(f,key); }
    bool Button(int kind,int button) {
        MauiEvent event;
        event.type=EMauiEventType(kind);
        event.button=EMauiJoystickButton(button);
        return nav.Button(e[0],event);
    }
    bool Analog(int axis,int x,int y,int trigger) {
        MauiEvent event;
        event.axis=EMauiJoystickAxis(axis);
        event.joystickX=std::int16_t(x);
        event.joystickY=std::int16_t(y);
        event.trigger=std::uint8_t(trigger);
        return nav.Analog(e[0],event);
    }
    void State() {
        std::printf("(%d%d%d%d%d%d:%d) ",nav.LeftDown(),nav.RightDown(),nav.Dirty(),
                    nav.previous,nav.next,nav.refresh,group.radioSelection);
    }
    void Mark(int bits) {
        if (bits&1) nav.Previous();
        if (bits&2) nav.Next();
        if (bits&4) nav.Refresh();
    }
    void Tick() { nav.Tick(); }
};
}
int main(int argc,char** argv) { return researchnav::Run<researchnav::Native>(argc,argv); }

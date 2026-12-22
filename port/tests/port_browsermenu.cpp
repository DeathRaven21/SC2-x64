#include "GameBrowser.h"
#include "UISceneRadio.h"
#include "browsermenu_fixture.h"

namespace browsermenu {
using namespace Moho;
struct Native {
    GameBrowserHost host;
    GameBrowser data{host};
    ui::Scene scene;
    ui::SceneRadio radio;
    ui::Element items[Size];
    Native() {
        host.controller=Controller();
        host.load=[&](const char* alias,const char* name) { mainmenu::Load(alias,name);return &scene; };
        host.bind=[](const char* name,auto id) { mainmenu::Add(name,U(id)); };
        host.unbind=mainmenu::Drop;
        host.remove=mainmenu::Remove;
        host.localize=Localize;
        host.transitions.hide=[](auto&) { mainmenu::Transition(false); };
        host.configureScrollbar=[&](auto& bar,auto& owner) { Check(&bar==items+Bar && &owner==&data); };
        host.scrollbarRange=[&](auto& bar,auto& bounds) {
            Check(&bar==items+Bar);
            Range(bounds[0],bounds[1],bounds[2],bounds[3]);
        };
        host.refreshRows=[&] { ScrollTo(data.scroll); };
        host.radio=&radio;
        radio.dispatch=[&](ui::Element& element,const MauiEvent& e) {
            Check(&element==items+Search && int(e.type)==21);
            Select(element.checked,true);
            return true;
        };
        scene.visible=Visible();
        scene.active=Active();
        for (U i=0;i<Size;++i) if (Include(i)) {
            items[i].name=Name(i);
            scene.AddLayer(items[i]);
        }
        items[Search].checked=Checked();
        data.maximum=Maximum();
        data.friendMaximum=FriendMaximum();
        data.status=17;
        data.reason=29;
    }
    void Initialize() {
        data.Initialize();
        if (Controller()) { Check(!data.initialized && !data.scene && data.status==17 && data.reason==29);return; }
        Check(data.initialized && !data.status && !data.reason && data.scene==&scene);
        for (U i=0;i<13;++i) {
            auto& row=data.rows[i];
            ui::Element* controls[]{row.button,row.lock,row.name,row.map,row.players,row.gameType,row.ping};
            for (U j=0;j<7;++j) Check(controls[j]==(Include(7*i+j)?items+7*i+j:nullptr));
        }
        Check(data.scrollbar==items+Bar && data.passwordGroup==items+Password && data.passwordEdit==items+Edit);
        Check(data.playersOnline==items+Online);
        for (U i=0;i<4;++i) Check(data.arrows[i]==items+NameArrow+i);
        Label(items[Connect].style.text.c_str());Label(items[Cancel].style.text.c_str());
    }
    void SetTab(U tab) {
        data.tab=tab;
        data.UpdateTitle();
        Label(items[Title].style.text.c_str());
        Flags(scene.visible,items[Online].visible,items[Friend].visible,items[Game].visible,
              items[Refresh].visible,items[Search].checked);
    }
    void Scroll(U kind,float value) {
        if (kind==0) data.ScrollLines(value);
        if (kind==1) data.ScrollPages(value);
        if (kind==2) data.ScrollTo(value);
        data.SetScrollbarRange();
    }
    void Shutdown() { data.Shutdown();Check(!data.initialized && !data.scene && !data.scrollbar); }
};
} // namespace browsermenu
int main(int argc,char** argv) { return browsermenu::Run<browsermenu::Native>(argc,argv); }
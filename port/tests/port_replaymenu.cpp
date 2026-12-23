#include "replaymenu_fixture.h"
#include "../src/moho/ReplayMenu.h"
#include "../src/moho/UISceneEdit.h"

namespace replaymenu {
using namespace Moho;
struct Native {
    ReplayMenuHost host;
    ReplayMenu menu{host};
    ui::Scene scene;
    ui::Element widgets[6];
    explicit Native(Trial t) {
        host.controller=t.Controller();
        scene.visible=t.Visible();
        scene.active=t.Active();
        for (int i=0;i<6;++i) {
            widgets[i].name=controls[i];
            widgets[i].kind=i==5?ui::Kind::List:i==4?ui::Kind::Edit:ui::Kind::Label;
            scene.AddLayer(widgets[i]);
        }
        auto& edit=widgets[4];
        edit.visible=t.Available();
        edit.style.text="test replay";
        host.load=[this](const char* alias,const char* file) {
            mainmenu::Load(alias,file);
            return &scene;
        };
        host.remove=mainmenu::Remove;
        host.transitions.show=[](ui::Scene&){mainmenu::Transition(true);};
        host.transitions.hide=[](ui::Scene&){mainmenu::Transition(false);};
        host.bind=[](const char* name,ReplayAction action){mainmenu::Add(name,U(action));};
        host.unbind=mainmenu::Drop;
        host.localize=Local;
        host.setText=[](ui::Element& e,const std::string& value){Action(e.name.c_str(),value);};
        host.editFocus=[](ui::Element&,bool value){mainmenu::Service("edit",value);};
        host.refreshList=[](ui::ListBox& list) {
            std::printf(" populate");
            list.items.assign(rows,rows+3);
        };
        host.saveReplay=[](const std::string& text){Action("save",text);};
        host.loadReplay=[](const std::string& text){Action("load",text);};
        host.deleteReplay=[](const std::string& text){Action("delete",text);};
        if (t.i%3==1) host.setPaused=[](bool b){mainmenu::Service("pause",b);};
    }
    void Initialize() { menu.Initialize(); }
    void Open(int mode) { menu.Open(mode,true); }
    void Pick(int row) { menu.list.selected=row; }
    void Send(U action,U button) {
        MauiEvent event;
        event.keyCode=int(button);
        Check(menu.Dispatch(ReplayAction(action),event));
    }
    void Dump() {
        Check((menu.Current()!=nullptr)==menu.Initialized());
        Check(menu.Pending().empty());
        auto& edit=widgets[4];
        auto& caret=ui::EditBox(edit).c;
        State(menu.Initialized(),scene.visible,edit.visible,menu.Mode(),edit.style.text,
              unsigned(caret.first),unsigned(caret.cursor));
    }
    void Request(bool save) { menu.Request(save); }
    void Close() { menu.Activate(false); }
    void Shutdown() { menu.Shutdown();Check(!menu.Initialized()); }
};
} // namespace replaymenu
int main(int argc,char** argv) { return replaymenu::Run<replaymenu::Native>(argc,argv); }

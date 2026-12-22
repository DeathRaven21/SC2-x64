#include "matchmenu_fixture.h"
#include "../src/moho/MatchmakingMenu.h"

namespace matchmenu {
using namespace Moho;
struct Native {
    ui::Scene scene;
    ui::Element items[count];
    ui::SceneTicks ticks;
    MatchmakingHost host{ticks};
    MatchmakingMenu menu{host};

    Native() {
        Check(!menu.Initialized() && !menu.Active() && menu.CurrentOption()==0 &&
              menu.CurrentPlayer()==1 && !menu.inbox.pending && menu.catalog.ranked.empty());
        scene.visible=trial.Shown(count);
        scene.active=trial.Active();
        for (U i=0;i<count;++i) {
            auto& item=items[i];
            item.name=names[i];item.id=i;
            item.kind=ui::Kind::Group;
            item.visible=trial.Shown(i);
            item.selectionIndex=int(trial.Index(i));
            scene.AddLayer(item);
        }
        for (U i=0;i<3;++i) {
            auto& group=items[groups[i]];
            group.kind=ui::Kind::RadioGroup;
            group.radioSelection=trial.Initial(i);
            for (U j=0;j<size[i];++j) {
                U index=groups[i]+1+j;
                auto& child=items[index];
                child.kind=ui::Kind::Toggle;
                child.selectionIndex=int(j);
                child.checked=trial.SelectedFlag(index);
                child.SetParent(&group);
            }
        }
        items[status].style.text="waiting";
        ticks.handle=[](ui::Element& e,const MauiEvent& event){return Event(e.id,int(event.type));};
        host.controller=trial.Controller();
        host.load=[this](const char* alias,const char* name) {
            mainmenu::Load(alias,name);
            return &scene;
        };
        host.bind=[](const char* name,MatchmakingAction id){mainmenu::Add(name,U(id));};
        host.remove=mainmenu::Remove;
        host.unbind=mainmenu::Drop;
        host.transitions.hide=[](ui::Scene&){mainmenu::Transition(false);};
        host.transitions.show=[](ui::Scene&){mainmenu::Transition(true);};
        host.radio.dispatch=ticks.handle;
        host.radio.texture=[](ui::Element& e,unsigned texture){Texture(e.id,texture);};
        host.frameUpdates=Frame;
        host.localize=Localize;
        menu.ranked=trial.Ranked();
    }
    void Initialize() { menu.Initialize(); }
    void Start() {
        ticks.focus=trial.Prior()?&items[prior]:nullptr;
        menu.inbox.pending=true;
        for (U i=0;i<3;++i) items[groups[i]].radioSelection=trial.Selected(i);
        menu.Activate(true);
    }
    void Cycle(bool forward) { menu.NextOption(forward); }
    void Player(U i) { menu.SelectPlayer(items[i]); }
    void Hide() { menu.HideSelection(); }
    bool Input(U i,int type) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        return menu.Dispatch(MatchmakingAction(i),event);
    }
    void Stop() { menu.Activate(false); }
    void Shutdown() {
        menu.Shutdown();
        Check(menu.rows.names.empty() && menu.rows.selected.empty() && !menu.SavedFocus());
        menu.HideSelection();
        menu.NextOption(true);
        menu.SelectPlayer(items[firstName]);
    }
    void Rows() {
        for (int i=0;i<4;++i)
            Row(i,menu.rows.Name(i+1)->id,menu.rows.Selection(i+1)->id,menu.rows.Background(i).c_str());
    }
    void Report() const {
        auto index=[](ui::Element* item){return item?int(item->id):-1;};
        Summary(menu.Initialized(),menu.Active(),scene.visible,menu.inbox.pending,
                ticks.navigation,ticks.leftBlocked,menu.CurrentOption(),menu.CurrentPlayer(),
                index(ticks.focus),index(menu.SavedFocus()));
        for (auto& item:items) std::printf("%d",item.visible);
        for (U i=0;i<3;++i) {
            std::printf(" %d:",items[groups[i]].radioSelection);
            for (U j=0;j<size[i];++j) std::printf("%d",items[groups[i]+1+j].checked);
        }
        for (U i:{title,status,help}) Label(items[i].style.text);
    }
};
} // namespace matchmenu
int main(int argc,char** argv) { return matchmenu::Run<matchmenu::Native>(argc,argv); }
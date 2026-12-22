#include "listbox_fixture.h"
#include "customaisave_native.h"
#include "customaishow_fixture.h"
#include "../src/moho/MauiEvent.h"

namespace customaishow {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native : customaisave::Native {
    ui::Element blocker;
    ui::ListBox::Font font{20,2,listbox::Width};
    Native() {
        host.bind=[](const char* name,Action action) { Bind(name,U(action)); };
        host.unbind=Drop;
        host.remove=Remove;
        host.transitions.show=host.transitions.hide=[&](ui::Scene& s) {
            Check(&s==&scene && s.active);Visibility(s.visible);
        };
        menu.blocker=&blocker;
        menu.list.element=&list;
        menu.list.font=&font;
        list.visible=false;
    }
    void Status() {
        State(menu.slot,menu.initialized,menu.open,scene.visible,blocker.skipHit,menu.x,menu.y,
              menu.selection!=nullptr,U(menu.list.selected),list.visible,U(menu.list.items.size()),
              U(menu.index.elements.size()),U(menu.index.requests.size()));
    }
    void Invoke(Action action,ui::Element* element,U key=0) {
        MauiEvent event;
        event.keyCode=int(key);
        Check(menu.Dispatch(action,event,element));
        Status();
    }
    // These synthetic malformed settings cannot enter the paired run.
    // Check that a missing ordinary choice leaves its script default on
    // load, and an invalid display caption never indexes past the list.
    void Malformed() {
        GSMGameData game;
        auto& p=game.mPlayers.emplace(0,GSMPlayerData{})->second;
        p.mUnknown94={{"old","missing choices"}};
        p.mUnknown10=99;
        GameSessionManager session(game,99);
        Lobby lobby;
        lobby.session=&session;
        host.lobby=&lobby;
        Setup({});
        menu.slot=0;
        menu.LoadPlayer(p);
        bool found=false;
        for (auto& record:menu.records) {
            if (record->type!=ECAIT_Selection) continue;
            auto& item=static_cast<AIOption<OptionSelection>&>(*record);
            if (item.key=="plan") {
                Check(item.value.SelectedIndex()==0);
                item.value.selected="<modified>";
                found=true;
            }
        }
        bool submitted=false;
        lobby.submitPlayer=[&](auto& current,const GSMPlayerData& player,unsigned id) {
            Check(&current==&session && id==99);
            Check(!player.mUnknown94.count("plan") && player.mUnknown94.count("aitype"));
            submitted=true;
        };
        menu.Save();
        Check(found && submitted);
        Clear();
        host.lobby=nullptr;
    }
    void Test(Trial t) {
        customaisave::Session session(t,true);
        GameSessionManager inactive;
        if (!Active(t)) session.lobby.session=&inactive;
        host.lobby=&session.lobby;
        scene.visible=Visible(t);
        scene.active=SceneActive(t);
        Setup(t);
        Check(!vm.Run(validOptions,"@menu"));
        parent.rect.x0=t.Left();parent.rect.y0=t.Top();
        if (t.UseSettings()) menu.settings=t.Config();
        menu.Show(true,t.Slot());
        Status();
        ui::Element* select=nullptr;
        OptionControls* range=nullptr;
        for (auto& category:menu.categories) for (auto* p:category.options) {
            if (p->type==ECAIT_Selection && !select)
                select=static_cast<AIOption<OptionSelection>*>(p)->controls->button;
            if (p->type==ECAIT_Range && !range)
                range=static_cast<AIOption<OptionRanges>*>(p)->controls;
        }
        Invoke(Action::SetNumber,&blocker);
        Invoke(Action::SetString,&blocker);
        if (select) {
            Invoke(Action::ShowDropdown,select);
            menu.list.selected=Selected(t);
            Invoke(Action::PickSelection,&list);
        }
        if (range) {
            range->barActive=BarActive(t);
            range->bar->style.fill=float(t.i%200)*.005f;
            Invoke(Action::SetRange,range->bar,Key(t));
        }
        Dump();
        if (t.i&2048) {
            U n=0;
            for (auto& [element,option]:menu.index.elements) {
                if (option->type==ECAIT_Range)
                    static_cast<AIOption<OptionRanges>*>(option)->value.value=float(++n)/16.f;
            }
            Check(!n || n==6);
        }
        Invoke(Accept(t)?Action::OK:Action::Cancel,&blocker);
        customaisave::Map(menu.settings);
        Check(!menu.open && scene.Layers().empty());
        Clear();
        menu.Shutdown();
        Status();
        host.lobby=nullptr;
    }
};
} // namespace customaishow

int main(int argc,char** argv) {
    customaishow::Native{}.Malformed();
    return customaishow::Run<customaishow::Native>(argc,argv);
}
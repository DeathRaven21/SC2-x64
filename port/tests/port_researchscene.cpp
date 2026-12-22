#include "researchscene_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/ResearchScene.h"
#include "../src/moho/ObjectivePanel.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UISceneTextures.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/UserResearch.h"
extern "C" {
#include <lua.h>
}

namespace researchscene {
using namespace Moho;
using namespace Moho::ui;
struct Client {
    struct Manager final : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    ScriptState ui;
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserArmyContext player{0};
    UserArmy army;
    Scene tree,tip,secondary;
    Element widget[6],world;
    ObjectiveController input;
    bool allow=false;
    Element bg,frame,land,group;
    SceneActions bindings;
    SceneTextures textures;
    ResearchSceneHost host;
    ResearchScene scene{ui.Get(),orders,host};
    Plan p;
    explicit Client(Plan plan):p(plan) {
        LanguageSettings::Get().SetLanguageId(p.Locale());
        Check(!ui.Run(script,"@scene") && !ui.Run(p.Change().c_str(),"@case"));
        orders.player=&player;
        view.army=p.Army()?0:-1;
        player.armies={&army};
        army.mResearch[11].name="alpha";
        army.mVariable.mFaction=p.Faction();
        for (unsigned i=0;i<6;++i) {
            widget[i].name=names[i];
            tree.AddLayer(widget[i]);
        }
        input.secondary=p.Secondary()?&secondary:nullptr;
        input.secondaryActive=secondary.visible=p.SecondaryActive();
        secondary.active=p.Active();
        input.focus=[this](Element* e) {
            Check(e==&world || e==widget);
            Focus(e==widget);
        };
        input.gestures=Gesture;
        host.input=&input;
        host.world=&world;
        host.hudMap=Map;
        host.allowInput=[this](bool v){allow=v;};
        host.endCommand=EndCommand;
        host.hideObjective=HideObjective;
        host.prices=Prices;
        scene.navigation.rebuild=Rebuild;
        scene.navigation.tooltip=Tooltip;
        scene.tabs.refreshImage=[](Element& logo){Image(logo.style.textures[0].c_str());};
        tree.visible=tip.visible=p.Visible();
        tree.active=tip.active=p.Active();
        frame.name="grid_frame";tree.AddLayer(frame);
        bg.name="bg";tree.AddLayer(bg);
        land.name="rb_land";
        land.selectionIndex=7;
        land.kind=Kind::Toggle;
        group.kind=Kind::RadioGroup;
        if (p.Radio()) land.parent=&group;
        if (p.Button()) tree.AddLayer(land);
        host.controller=p.Controller();
        host.actions=&bindings;
        host.textures=&textures;
        host.transitions.hide=[this](Scene& s){Hide(&s==&secondary?2:&s==&tip);};
        host.transitions.show=[this](Scene& s){Show(&s==&secondary?2:&s==&tip);};
        host.load=[this](const char* name,const char* path) {
            Load(name,path);
            return !std::strcmp(name,"research")?&tree:&tip;
        };
        host.remove=Remove;
        host.rollover=[this](Element& control){Check(&control==&land);Over();};
    }
    void Initialize() {
        Check(scene.Initialize() && scene.gridFrame==&frame && scene.tabs.background==&bg);
        Check(scene.navigation.dirty && !scene.navigation.previous && !scene.navigation.next);
        Check(scene.Definitions().State()==ui.Get() && scene.Initial().State()==ui.Get());
        Check(scene.display.Subscribed());
        Check(scene.hover.tip==(p.Controller()?nullptr:&tip));
        auto entries=scene.panel.Nodes("UEF_LAND");
        if (p.Army()) {
            Check(entries.size()==1);
            bool local=!std::strcmp(p.Locale(),"jp");
            bool empty=local?p.index%7==0:p.index%11==0;
            Check(entries[0].icon==(empty?"":(local?"j":"i")+std::to_string(p.index)));
        }
        Output(!tree.visible,!p.Controller()&&!tip.visible,unsigned(bindings.Size()),
               scene.display.focus()==&army,land.checked,group.radioSelection,
               scene.tabs.Category(),scene.tabs.Faction(),scene.panel.Grid().elementWidth,textures.Names());
    }
    bool Dispatch(int index,int key,int type,int button) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        event.keyCode=key;
        event.button=EMauiJoystickButton(button);
        return bindings.Dispatch(land,event,actions[index],"long action argument");
    }
    void Ready(float value) {
        army.mVariable.mEconomy.mValues[0].mResearch=value;
        scene.Refresh();
    }
    void Request(bool value,bool hidden,bool locked,bool open) {
        scene.actions.viewBlocked=hidden;
        scene.actions.SetLocked(locked);
        if (open) scene.Open();
        else scene.Show(value);
        Check(scene.navigation.open==scene.actions.Open());
        State(tree.visible,!p.Controller() && tip.visible,scene.actions.Open(),allow,
              input.navigation,input.secondaryActive,input.secondaryAllowed,secondary.visible,
              scene.tabs.Faction(),widget[5].style.text);
    }
    void Shutdown() {
        scene.Shutdown();
        Check(!bindings.Size() && !scene.hover.tree && !scene.display.Subscribed() && !lua_gettop(ui.Get()));
    }
};
static void FailurePaths() {
    // A failed tip or script import must not leave subscriptions referring
    // to destroyed controls, or aliases in the host's shared action registry.
    Client client{Plan{0}};
    unsigned releases=0;
    client.host.remove=[&](const char*){ ++releases; };
    client.host.load=[&](const char* alias,const char*) -> Scene* {
        return std::strcmp(alias,"research")?nullptr:&client.tree;
    };
    Check(!client.scene.Initialize() && releases==2);
    client.host.load=[&](const char* alias,const char*) {
        return std::strcmp(alias,"research")?&client.tip:&client.tree;
    };
    Check(!client.ui.Run("function import() error('grid') end","@broken"));
    try {
        client.scene.Initialize();
        Check(false);
    } catch (const LuaRuntimeError&) {}
    Check(!client.bindings.Size() && !client.scene.display.Subscribed() && releases==4);
    Check(!lua_gettop(client.ui.Get()) && !client.scene.hover.tree && !client.scene.hover.tip);
}
}
int main(int argc,char** argv) {
    researchscene::FailurePaths();
    return researchscene::Execute<researchscene::Client>(argc,argv);
}

#include "RankedMenu.h"
#include "GameSessionManager.h"
#include "SharedRandom.h"
#include "SkirmishSetup.h"
#include "UserPrefs.h"
#include "rankedmenu_fixture.h"
#include "skirmishmaps_fixture.h"

namespace rankedmenu {
using namespace Moho;
struct Port {
    RankedMenuHost host;
    CUserPrefs prefs;
    SkirmishSetup maps,empty;
    GameSessionManager manager;
    GameSessionManager* session=nullptr;
    bool transitioning=false,dlc=false;
    std::function<void()> matched;
    std::unique_ptr<SharedRandom> random;
    ui::Scene panel;
    ui::Element items[Count];
    std::unique_ptr<RankedMenu> menu;
    Port() {
        ScriptState vm;
        Check(!vm.Run(skirmishmaps::script,"@maps") && !vm.Run("seed=0","@case"));
        SkirmishSetup::MatchPools pools;
        pools.ids[0].insert("arena_1");
        pools.ids[1].insert("arena_2");
        maps.Load(vm.Get(),skirmishmaps::Paths(),pools);
        host.load=[&](const char* name,const char* file) { mainmenu::Load(name,file);return &panel; };
        host.transitions.show=[](auto&) { mainmenu::Transition(true); };
        host.transitions.hide=[](auto&) { mainmenu::Transition(false); };
        host.remove=mainmenu::Remove;
        host.bind=[](const char* name,RankedAction a) { mainmenu::Add(name,U(a)); };
        host.unbind=mainmenu::Drop;
        host.mainMenu=[](bool yes) { Service("main",yes); };
        host.frameUpdates=[](bool yes) { Service("frame",yes); };
        host.localize=Lookup;
        host.radio.dispatch=[](ui::Element& e,const MauiEvent& event) {
            Check(event.type==21 && !event.keyCode);CheckRadio(e.id);return false;
        };
        host.refresh=[](ui::Element& e) { Refresh(e.id,e.enabled); };
        host.dlcEnabled=&dlc;
        host.activateMods=[] { std::printf(" mods"); };
        host.loadSetup=[](bool yes,bool value) { Check(yes);Service("setup",value); };
        host.ticks=[] { return trial.Ticks(); };
        host.setMode=[](int mode) { Check(mode==3);std::printf(" mode3"); };
        host.findGame=[](const GSMGameData& g,const RankedRequest& request) {
            Check(!g.mUnknownD0 && g.mUnknown44==1000 && !g.mUnknownDC && !g.mUnknown40 &&
                  g.mUnknown24==2 && g.mUnknownD1 && g.mUnknownD4==99 && !g.mUnknownDD &&
                  !g.mUnknown154 && g.mUnknown14==3);
            Game(g.mUnknown48.c_str(),g.mUnknown64.c_str(),g.mUnknown84.c_str(),g.mVictory.c_str(),
                 g.mUnknownBC,g.mUnknown1B7,request.mode,request.faction,request.challenge);
            return trial.Accepted();
        };
        host.cancelMatch=[] { std::printf(" cancel"); };
        host.adjustRange=[](bool inc) { Service("range",inc); };
        host.displayName=[] { return trial.Name(); };
        host.hasAvatar=[] { return trial.AvatarReady(); };
        host.applyAvatar=[](ui::Element& e) { Check(e.visible && e.id==Avatar);std::printf(" avatar"); };
        host.session=&session;
        host.transitioning=&transitioning;
        host.watchMatch=[&](GameSessionManager* s,auto fn) {
            Check(s==&manager);
            matched=std::move(fn);
            std::printf(" event9");
        };
        host.watchReady=[] { std::printf(" event13"); };
        for (U i=0;i<Count;++i) {
            auto& e=items[i];
            e.name=names[i];
            e.id=i;
            if (i==Modes || i==Factions || i==Tabs) e.kind=ui::Kind::RadioGroup;
            else if (trial.Radio(i)) e.kind=ui::Kind::Toggle;
            e.selectionIndex=int(i);
            if (parents[i]!=Count) e.SetParent(items+parents[i]);
            panel.AddLayer(e);
        }
    }
    void Start() {
        host.controller=trial.Controller();
        host.catalogReady=trial.Ready();
        host.preferences=trial.Prefs()?&prefs:nullptr;
        prefs.WriteInt("profile.current",trial.Index());
        if (trial.Preference()!=-2) prefs.WriteInt(trial.Key(),trial.Preference());
        host.catalog=trial.Maps()?&maps:&empty;
        random=std::make_unique<SharedRandom>(0,trial.Seed());
        host.random=random.get();
        dlc=trial.DLC();
        transitioning=true;
        session=nullptr;
        matched={};
        panel.visible=trial.Visible();
        panel.active=trial.Active();
        for (auto& e:items) {
            e.visible=true;
            e.enabled=trial.Enabled();
            e.checked=false;
            e.style.text="initial";
            e.style.color=0;
            e.radioSelection=-1;
        }
        menu=std::make_unique<RankedMenu>(host);
        menu->challenge=trial.i&1;
        if (trial.i&1) menu->Initialize();
    }
    void Activate(bool show) { menu->Activate(show); }
    bool Dispatch(U action,U key) {
        MauiEvent e;
        e.keyCode=key;
        return menu->Dispatch(RankedAction(action),items[Source],e);
    }
    void Status() {
        Check(menu->Status(trial.Session()?&manager:nullptr,trial.Status(),
                           {trial.Min(),trial.Max(),trial.PlayerRating()}));
    }
    void Matched() { Check(bool(matched));matched(); }
    void Dump() {
        U visible=0,enabled=0,checked=0;
        for (auto& e:items) {
            if (e.visible) visible|=1u<<e.id;
            if (e.enabled) enabled|=1u<<e.id;
            if (e.checked) checked|=1u<<e.id;
        }
        State(menu->initialized,menu->active,panel.visible,menu->challenge,session!=nullptr,transitioning,
              menu->mode,menu->faction,menu->tab,visible,enabled,checked,
              items[RankedText].style.color,items[UnrankedText].style.color,prefs.ReadInt(trial.Key(),-2));
        for (auto j:labels) std::printf(" [%s]",items[j].style.text.c_str());
    }
    void Stop() { menu->Update();menu->Shutdown();Check(!menu->menu && !menu->initialized);menu.reset(); }
};
} // namespace rankedmenu
int main(int argc,char** argv) { return rankedmenu::Run<rankedmenu::Port>(argc,argv); }

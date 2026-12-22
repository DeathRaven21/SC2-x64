#include "skirmishflow_fixture.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishflow {
using namespace Moho;
struct Native {
    ScriptState vm;
    SkirmishMenuHost host;
    SkirmishSetup catalog;
    std::unique_ptr<SkirmishMenu> state;
    std::shared_ptr<GameSessionManager> manager;
    ui::Scene scene,backdrop;
    ui::Element items[Count],rings,defaultFocus;
    bool nav=false,changed=false,dlc=false;
    Native() {
        Check(!vm.Run(script,"@settings"));
        host.lua=vm.Get();
        host.catalog=&catalog;
        host.navigation=&nav;
        host.navigationChanged=&changed;
        host.dlcEnabled=&dlc;
        host.defaultFocus=&defaultFocus;
        host.backdrop=&backdrop;
        rings.name="g_rings";
        backdrop.AddLayer(rings);
        defaultFocus.name="default";
        host.preferenceInt=Integer;
        host.preference=[&](const char* key) {
            Check(!std::strcmp(key,"profile"));
            lua_getglobal(vm.Get(),key);
            LuaObject result(vm.Get(),-1);
            lua_pop(vm.Get(),1);
            return result;
        };
        host.storePreference=[](const char* key,const LuaObject&) { std::printf(" store(%s)",key); };
        host.localize=Lookup;
        host.currentSession=[](const GameSessionManager*) { return trial.Current(); };
        host.lastScenario=[] { return "beta"; };
        host.focus=[](ui::Element* e) { Focus(e->name.c_str()); };
        host.transitions.show=[](ui::Scene&) { mainmenu::Transition(true); };
        host.transitions.hide=[](ui::Scene&) { mainmenu::Transition(false); };
        host.resize=[](bool b) { Service("resize",b); };
        host.sessionEvents=[](bool b) { Service("session",b); };
        host.actions=[](bool b) { Service("actions",b); };
        host.frameUpdates=[](bool b) { Service("frame",b); };
        host.speaking=[](bool b) { Service("speaking",b); };
        host.prepare=Texture;
        host.refresh=[](ui::Element& e) { Check(e.name==names[Mic]);std::printf(" refresh"); };
        host.loadSetup=[](bool yes,bool dlc) { Check(yes);Service("load",dlc); };
        host.applyMap=[] { std::printf(" apply"); };
        host.displayMap=[&] { Scene(state->map?state->map->id.c_str():nullptr); };
        host.fillMapList=[] { std::printf(" fill"); };
        host.refreshPlayers=[] { std::printf(" players"); };
        host.selectHost=[] { std::printf(" host"); };
        host.selectSeat=Select;
        host.applyOptions=[](GSMGameData&,bool b) { Service("options",b); };
        host.displayOptions=[](const GSMGameData& game) { std::printf(" settings(%s)",game.mUnknown84.c_str()); };
        host.submitPlayer=[](const GSMPlayerData& player) { Submit(player.mUnknown10,player.mUnknown3C); };
        host.loadPacks=[](bool b) { Service("packs",b);return trial.Packs(); };
        host.dialogVisible=[] { return trial.Dialog(); };
        host.selectorVisible=[] { return trial.Selector(); };
        host.exclusionsVisible=[] { return trial.Exclusions(); };
        host.toggleDialog=[](bool b) { Service("dialog",b); };
        host.closeSelector=[] { std::printf(" selector"); };
        host.closeExclusions=[] { std::printf(" exclusions"); };
        host.warning=[](const std::string& msg,const std::string& ok) { Warning(msg.c_str(),ok.c_str()); };
    }
    void Start() {
        Check(!vm.Run("setup("+std::to_string(trial.i)+")","@case"));
        std::vector<std::string> paths;
        if (trial.Maps()) paths={"/maps/beta/beta_scenario.lua","/maps/alpha/alpha_scenario.lua"};
        catalog.Load(vm.Get(),paths,SkirmishSetup::MatchPools{});
        manager=GameSessionManager::Create();
        if (trial.Hosting()) {
            GSMGameData game;
            game.mUnknown84=trial.TitleText();
            GSMPlayerData player;
            player.mUnknown10=trial.Index();player.mUnknown28=trial.Slot();
            manager->Host(game,player);
        }
        host.session=trial.MissingSession()?nullptr:manager.get();
        host.controller=trial.Controller();
        scene=ui::Scene{};
        scene.visible=false;
        scene.active=trial.Active();
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.name=names[j];
            e.visible=trial.Visible(j);
            e.style.text="initial";
            if (trial.Has(j)) scene.AddLayer(e);
        }
        nav=changed=false;
        dlc=trial.DLC();
        rings.visible=true;
        state=std::make_unique<SkirmishMenu>(host);
        state->menu=&scene;
        state->initialized=true;
        state->changed=trial.Changed();
    }
    void Activate(bool yes) {
        if (yes) state->Open(trial.Mode(),trial.Extra());
        else state->Close();
        Check(!lua_gettop(vm.Get()));
    }
    void Dump() {
        U mask=0;
        for (U i=0;i<Count;++i) if (items[i].visible) mask|=1u<<i;
        std::string text[]{items[Title].style.text,items[Game].style.text,items[Chat].style.text};
        Status(mask,state->active,scene.visible,nav,changed,rings.visible,state->mode,state->extra,
               state->localIndex,state->multiplayer+2*state->refreshMap+4*state->refreshSlots,text);
    }
    void Stop() {
        Check(!vm.Run(trial.Verify(),"@verify"));
        state.reset();
        manager.reset();
    }
};
} // namespace skirmishflow
int main(int argc,char** argv) { return skirmishflow::Run<skirmishflow::Native>(argc,argv); }

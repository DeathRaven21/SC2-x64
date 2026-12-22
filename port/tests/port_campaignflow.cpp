#include "campaignmenu_native.h"
#include "campaignflow_fixture.h"
#include "../src/moho/GameSessionManager.h"

namespace campaignflow {
using namespace Moho;
struct Native : campaignmenu::Native {
    GameSessionManager session;
    bool nav=false,changed=false;
    ui::Element fallback;
    Native() {
        fallback.name="default";
        host.defaultFocus=&fallback;
        host.navigation=&nav;
        host.navigationChanged=&changed;
        host.backdrop=screens;
        host.play=Sound;host.launch=Launch;
        host.selectOperation=Select;host.refreshDifficulty=Difficulty;
        host.focus=[](auto* e){Focus(e?e->name.c_str():nullptr);};
        host.check=[](auto& e){campaignprogress::Mark(e.name.c_str());};
        host.refresh=[](auto& e){campaignprogress::Touch(e.name.c_str(),e.enabled);};
        host.prepare=[](auto& e){Check(e.name=="faction_logo");Logo(e.style.textures[0].c_str());};
        host.transitions.show=[&](auto& s){Show(&s==screens?0:1);};
        host.startPreload=[&](auto& task) {
            Check(task.Status()==BackgroundStatus::Pending && state.Preloading());
            Queued();
        };
        host.preference=[&](const char* key) {
            std::printf(" pref(%s)",key);
            auto* L=vm.Get();
            lua_getglobal(L,key);
            LuaObject result(L,-1);
            lua_pop(L,1);
            return result;
        };
        host.preferenceInt=[](const char* key,int fallback) {
            std::printf(" current(%s,%d)",key,fallback);
            return 1;
        };
        host.closeSession=[&](auto& owner,bool force) { Check(force && &owner==&session);Close(); };
        Check(!vm.Run(setup,"@flow"));
    }
    void Test(Case t) {
        auto* L=vm.Get();
        Check(!vm.Run(t.Script(),"@case"));
        std::vector<std::string> menu{controls[2],controls[3],controls[4]};
        for (int j=0;j<5;++j) if (t.Has(j)) menu.emplace_back(names[j]);
        std::vector<std::string> selection{controls[0],controls[1]};
        if (t.Wheel()) selection.emplace_back("rs_menu_wheel");
        campaignmenu::Panel(screens[0],menu);
        campaignmenu::Panel(screens[1],selection);
        for (int j=0;j<2;++j) {
            screens[j].visible=t.Visible(j);
            screens[j].active=t.Active(j);
        }
        host.controller=t.Controller();
        host.resetFrontend=t.Reset()?Reset:nullptr;
        host.session=t.Session()?&session:nullptr;
        host.currentSession=[t](auto*) { return t.Current(); };
        nav=true;changed=false;
        state.unlock=false;
        state.faction.clear();state.operation.clear();
        state.skipNIS=t.i&4;
        auto inspect=[&] {
            auto* title=screens[0].Find(names[0]);
            auto* rings=screens[0].Find(names[3]);
            auto* skip=screens[0].Find(names[4]);
            State(state.faction.c_str(),title?title->style.text.c_str():"",screens[0].visible,
                  screens[1].visible,rings && rings->visible,state.skipNIS,skip && skip->visible,
                  state.Preloading(),nav,changed,host.session!=nullptr);
        };
        if (t.i&2) { Check(state.StartTutorial());inspect(); }
        state.Activate(true);inspect();
        state.SelectFaction(t.Faction());inspect();
        Check(state.StartTutorial());inspect();
        state.Activate(false);inspect();
        state.Shutdown();
        Check(!state.Preloading() && !lua_gettop(L));
    }
};
} // namespace campaignflow

int main(int argc,char** argv) { return campaignflow::Run<campaignflow::Native>(argc,argv); }
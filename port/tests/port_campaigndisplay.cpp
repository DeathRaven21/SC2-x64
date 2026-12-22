#include "campaignmenu_native.h"
#include "campaigndisplay_fixture.h"

namespace campaigndisplay {
using namespace Moho;
struct Native {
    ScriptState vm;
    CampaignHost host;
    CampaignMenu menu{CommandLine(0,nullptr),host};
    ui::Scene panel;
    int current=0;
    Native() {
        host.lua=vm.Get();
        host.prepare=[](ui::Element& e) {
            const int count=e.name.rfind("progress_",0)==0?4:1;
            for (int j=0;j<count;++j) Image(e.name.c_str(),e.style.textures[j].c_str());
        };
        host.tooltip=Lookup;
        host.preference=[&](const char* key) {
            Profile(key);
            auto* L=vm.Get();
            lua_getglobal(L,key);
            LuaObject value(L,-1);
            lua_pop(L,1);
            return value;
        };
        host.preferenceInt=[&](const char* key,int fallback) {
            Current(key,fallback);
            return current;
        };
        Check(!vm.Run(setup,"@display"));
    }
    void Test(Case t) {
        host.controller=t.Controller();
        current=t.Current();
        std::vector<std::string> controls;
        for (int j=0;j<Count;++j) if (t.Has(j)) controls.emplace_back(names[j]);
        campaignmenu::Panel(panel,controls);
        Check(!vm.Run(t.Script(),"@case"));
        menu.menu=&panel;
        menu.faction=t.Faction();
        menu.operation=operations[t.Operation()];
        menu.difficulty=t.Level();
        menu.ShowDifficulty();
        if (auto* label=panel.Find(names[t.Controller()])) Label(label->name.c_str(),label->style.text.c_str());
        menu.SetProgress(false);
        menu.SetProgress(true);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace campaigndisplay

int main(int argc,char** argv) { return campaigndisplay::Run<campaigndisplay::Native>(argc,argv); }
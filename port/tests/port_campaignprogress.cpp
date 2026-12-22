#include "campaignmenu_native.h"
#include "campaignprogress_fixture.h"

namespace campaignprogress {
using namespace Moho;
struct Native : campaignmenu::Native {
    Native() {
        state.menu=screens;
        state.selection=screens+1;
        host.check=[](auto& e) { Check(e.checked);Mark(e.name.c_str()); };
        host.refresh=[](auto& e) { Touch(e.name.c_str(),e.enabled); };
        host.prepare=[](auto& e) { Style(e.name.c_str(),e.style.textures[0].c_str()); };
        host.selectOperation=Select;
        campaignmenu::Panel(screens[1],{controls[0],controls[1]});
        Check(!vm.Run(setup,"@progress"));
    }
    void Test(Case t) {
        std::vector<std::string> menu;
        for (int j=2;j<Count;++j) if (t.Has(j)) menu.emplace_back(controls[j]);
        campaignmenu::Panel(screens[0],menu);
        Check(!vm.Run(t.Script(),"@case"));
        state.operation="PREV";
        state.unlock=t.Unlock();
        host.controller=t.Controller();
        state.operationsPerFaction=t.Size();
        state.RefreshFactions();
        state.RefreshProgress();
        for (const auto& id:state.completed) Id(id.c_str());
        auto* L=vm.Get();
        lua_getglobal(L,"calls");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
        Check(!lua_gettop(L));
    }
};
} // namespace campaignprogress

int main(int argc,char** argv) { return campaignprogress::Run<campaignprogress::Native>(argc,argv); }
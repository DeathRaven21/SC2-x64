#include "commandscene_fixture.h"
#include "../src/moho/HudCommandScene.h"
#include "../src/moho/LuaTable.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UISceneTextures.h"
extern "C" {
#include <lua.h>
}

namespace commandscene {
using namespace Moho;
struct Native {
    ScriptState vm;
    void Test(Trial trial) {
        auto* L=vm.Get();
        Check(!vm.Run(trial.Script(),"@commands"));
        ui::Scene pages[2];
        ui::Element controls[N],children[4];
        for (int j=0;j<2;++j) {
            pages[j].visible=trial.Visible(j);
            pages[j].active=trial.Active(j);
        }
        for (int i=0;i<N;++i) {
            auto& e=controls[i];
            e.id=i;
            e.name=Name(i);
            e.visible=trial.Shown(i);
            if (i>=4 && i<8) {
                children[i-4].visible=true;
                e.children.push_back(children+i-4);
            }
            if (trial.Present(i)) pages[0].AddLayer(e);
        }
        ui::HudCommandHost host;
        host.controller=trial.Pad();
        host.lua=L;
        host.load=[&](const char* alias,const char* file) {
            Opened(alias,file);
            return pages+(std::string(alias)=="ingame_commands");
        };
        host.remove=Removed;
        host.transitions.hide=[&](ui::Scene& s) { std::printf(" hide%u",unsigned(&s-pages)); };
        host.bind=[](const char* name,ui::CommandAction action) { Registered(name,unsigned(action)); };
        host.unbind=Drop;
        bool installed=false;
        ui::SceneTextures pending;
        host.prefetch=[&](const std::string& path) { pending.Queue(path); };
        if (trial.View()) host.installOrderHandler=[&] { installed=true; };
        {
            ui::HudCommandScene owner(host);
            Check(!owner.panel.scene && !owner.commands && !owner.panel.requested &&
                  !owner.cannon && owner.common==0x80000000u && !owner.hovered);
            Check(owner.controllerAbilities.empty() && owner.controllerGroups[0].empty() &&
                  owner.controllerGroups[1].empty() && owner.abilities.empty() && owner.names.empty() &&
                  owner.available.empty() && !owner.stock.nuke && !owner.stock.antiNuke &&
                  !owner.stock.emp && !owner.stock.redirect);
            for (auto& s:owner.buttons) Check(s.empty());
            for (auto& row:owner.directions)
                Check(!row.icon && !row.flash && !row.status && row.command==0x80000000u &&
                      row.ability.empty() && !row.index);
            for (auto& row:owner.costs) Check(!row.group && !row.icon && !row.mass && !row.energy);
            owner.Initialize();
            Check(owner.panel.scene==pages && owner.commands==(trial.Pad()?pages+1:nullptr));
            Check(LuaIsTable(owner.orders) && LuaIsTable(owner.keys)!=trial.Pad());
            auto show=[](const ui::Element* e) { Control(e?e->id:~0u); };
            for (auto* e:owner.labels) show(e);
            for (auto& d:owner.directions) {
                show(d.icon);show(d.flash);show(d.status);Control(d.index);
                d.ability="owned_command_text_long_enough_to_allocate";
            }
            for (auto& c:owner.counts) { show(c.background);show(c.queued);show(c.value); }
            for (auto& c:owner.costs) { show(c.group);show(c.icon);show(c.mass);show(c.energy); }
            for (auto& e:controls) std::printf("%d",int(e.visible));
            for (auto& e:children) std::printf("%d",int(e.visible));
            std::printf(" %d%d%d",int(pages[0].visible),int(pages[1].visible),int(installed));
            for (auto& path:pending.Names()) Prefetch(path.c_str());
            owner.activeAbility="another_active_command_identifier";
            owner.Shutdown();
            Check(!owner.panel.scene && !owner.commands);
        }
        Check(!vm.Run(trial.Verify(),"@verify") && !lua_gettop(L));
    }
};
} // namespace commandscene

int main(int argc,char** argv) {
    return commandscene::Run<commandscene::Native>(argc,argv);
}

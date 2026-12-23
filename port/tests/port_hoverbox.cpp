#include "hoverbox_fixture.h"
#include "HoverBox.h"
#include "ScriptState.h"
#include "UISceneTextures.h"
extern "C" {
#include <lua.h>
}

namespace hoverbox {
using namespace Moho;
struct Native {
    ScriptState vm;
    std::vector<std::string> keys=Names();
    std::array<ui::Element,160> items{};
    Native() {
        for (U i=0;i<keys.size();++i) items[i].name=keys[i];
    }
    void Item(const ui::Element* item) {
        U index=item?1+U(item-items.data()):0;
        Check(index<=keys.size());
        std::printf("%02x",index);
    }
    void Test(Input t) {
        ui::Scene scene;
        scene.visible=t.Visible();
        scene.active=t.Active();
        for (U i=0;i<keys.size();++i) if (t.Include(i)) scene.AddLayer(items[i]);
        ui::SceneTextures textures;
        ui::HoverBoxHost host;
        ui::ObjectiveController controls;
        LuaObject env;
        const void* table=nullptr;
        host.lua=vm.Get();
        host.controller=t.Controller();
        host.textures=&textures;
        host.load=[&](const char* alias,const char* name) {
            Alias(alias);Alias(name);
            std::printf(" L");
            return &scene;
        };
        host.remove=[](const char* alias) { Alias(alias);std::printf(" X"); };
        host.transitions.hide=[](ui::Scene&) { std::printf(" H"); };
        host.transitions.show=[](ui::Scene&) { std::printf(" S"); };
        host.script=[&](lua_State* state,const char* path,const LuaReference* value) {
            Script(path);
            Check(state==host.lua && value->Push() && lua_istable(state,-1));
            table=lua_topointer(state,-1);
            lua_pop(state,1);
            std::printf(" R%d",t.Script());
            return t.Script();
        };
        host.list=[&](const char* root,const char* wildcard,bool recurse) {
            Path(root,wildcard,recurse);
            return t.Files();
        };
        {
            ui::HoverBox panel(host,controls,env);
            Check(!controls.secondary && !controls.secondaryActive && controls.secondaryAllowed && !env.State());
            panel.Show(true);
            Check(!controls.secondaryActive);
            Check(panel.Initialize() && controls.secondary==&scene && !panel.Initialize());
            Check(env.Push() && table && table==lua_topointer(host.lua,-1));
            lua_pop(host.lua,1);
            std::printf(" %s ",panel.iconRoot.c_str());
            for (auto& row:panel.rows) {
                for (auto* item:{row.group,row.health,row.vet,row.shield,row.healthBar,row.shieldBar,
                        row.vetBar,row.name,row.casual,row.devName,row.healthLabel,row.shieldLabel,row.rank,
                        row.mass,row.energy,row.research,row.count,row.icon}) Item(item);
                for (auto* rank:row.ranks) Item(rank);
            }
            auto& pad=panel.pad;
            Item(pad.healthBar);Item(pad.icon);Item(pad.name);
            for (auto* rank:pad.ranks) Item(rank);
            for (auto* item:{pad.countLabel,pad.count,pad.resource,pad.massLabel,pad.mass,
                            pad.energyLabel,pad.energy,pad.researchLabel,pad.research}) Item(item);
            for (auto& name:textures.Names()) std::printf(" q%s",name.c_str());
            controls.secondaryAllowed=t.Allowed();
            for (U i=0;i<4;++i) {
                host.hidden=t.Hidden(i);
                panel.Show(t.Request(i));
                Trace(scene.visible,controls.secondaryActive,controls.secondaryAllowed);
            }
            panel.Shutdown();
            Check(!controls.secondary && !panel.rows.front().group && !panel.pad.name);
        }
        Check(!env.State() && !lua_gettop(host.lua));
    }
};
} // namespace hoverbox

int main(int argc,char** argv) {
    return hoverbox::Run<hoverbox::Native>(argc,argv);
}

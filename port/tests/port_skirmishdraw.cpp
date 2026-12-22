#include "skirmishdraw_fixture.h"
#include "../src/moho/SkirmishPlayerMenu.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishdraw {
using namespace Moho;
struct Native {
    ScriptState vm;
    SkirmishSetup setup;
    ui::Scene scene;
    ui::Element items[Count];
    SkirmishMenuHost lobbyHost;
    SkirmishMenu lobby{lobbyHost};
    SkirmishPlayerMenuHost host;
    SkirmishPlayerMenu menu{host};
    Native() {
        Check(!vm.Run(script,"@display"));
        setup.Load(vm.Get(),{},SkirmishSetup::MatchPools{});
        lobbyHost.lua=vm.Get();
        lobbyHost.catalog=&setup;
        lobbyHost.reader=[](lua_State* state,const char* path,const LuaReference* env) {
            Check(!std::strcmp(path,"/lua/common/GameColors.lua") && env->Push());
            lua_getglobal(state,"palette");
            lua_getfield(state,-1,"GameColors");
            lua_setfield(state,-3,"GameColors");
            lua_pop(state,2);
            return true;
        };
        host.skirmish=&lobby;
        host.localize=Localize;
        host.refresh=[&](ui::Element& e) { Refresh(U(&e-items),e.buttonState); };
        menu.menu=&scene;
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.name=Name(j);
            e.visible=true;
            e.style.text="old";
            if (j<Left) {
                e.selectionIndex=int(trial.Position(j));
                e.buttonState=trial.State(j);
            }
            if (auto parent=Parent(j);parent>=0) e.SetParent(&items[parent]);
            scene.AddLayer(e);
        }
        menu.selected=&items[trial.Selected()];
        items[Color].userData=-8;
        auto& p=menu.player;
        p.mUnknown24=trial.Team();
        p.mUnknown29=static_cast<unsigned char>(trial.WhichFaction());
        p.mUnknown34=trial.Any();
        p.mUnknown2A=trial.Human();
        p.mUnknown20=trial.ColorIndex();
        p.mUnknown40=trial.Player();
        p.mDifficulty=trial.Difficulty();
    }
    void Show() { menu.Display(); }
    void DumpState() {
        U mask[2]{};
        for (U j=0;j<Count;++j) if (items[j].visible) mask[j/32]|=1u<<(j%32);
        Dump(U(items[Color].userData),mask[0],mask[1]);
        for (U j=Key;j<Count;++j)
            Field(j==Faction || j==Color?items[j].style.textures[0]:items[j].style.text);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace skirmishdraw
int main(int argc,char** argv) {
    return skirmishdraw::Run<skirmishdraw::Native>(argc,argv);
}

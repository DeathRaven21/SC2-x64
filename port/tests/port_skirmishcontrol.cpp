#include "skirmishcontrol_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UISceneTextures.h"
extern "C" {
#include <lua.h>
}

namespace skirmishcontrol {
using namespace Moho;
struct Native {
    ScriptState vm;
    SkirmishMenuHost host;
    ui::Scene scene;
    ui::SceneTextures queue;
    ui::Element items[Count];
    std::shared_ptr<GameSessionManager> session;
    SkirmishMenu menu{host};
    Native() {
        Check(!vm.Run(script,"@settings"));
        GSMGameData game;
        for (U j=0;j<4;++j) if (trial.PlayerAt(j)) {
            GSMPlayerData player;
            player.mUnknown10=33+j;
            player.mUnknown28=static_cast<unsigned char>(j);
            player.mUnknown2A=trial.Human(j);
            player.mUnknown35=static_cast<unsigned char>(trial.Position(j));
            game.mPlayers.emplace(player.mUnknown28,player);
        }
        if (trial.Host()) session=GameSessionManager::Create(game,33);
        else {
            session=GameSessionManager::Create();
            session->NotifyJoin(true,0,game,game.mPlayers.begin()->second);
        }
        host.lua=vm.Get();
        host.session=session.get();
        host.controller=true;
        host.textures=&queue;
        queue.collecting=true;
        host.localize=Loc;
        host.refresh=[](ui::Element& e) { Refresh(e.name.c_str(),e.buttonState); };
        menu.menu=&scene;
        menu.multiplayer=trial.Multiplayer();
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.name=Name(j);
            e.checked=trial.Checked(j);
            e.visible=trial.Visible(j);
            e.buttonState=trial.State(j);
            if (trial.Has(j)) scene.AddLayer(e);
        }
        items[Label].SetParent(&items[Context]);
    }
    void Setting(U index) { menu.SelectSetting(int(index)); }
    void Select(U row) { menu.SelectSeat(int(row)); }
    void Clear() { menu.ClearSelection(); }
    void DumpState() {
        U focus=Count,visible=0;
        for (U j=0;j<Count;++j) {
            if (menu.controllerFocus==&items[j]) focus=j;
            if (items[j].visible) visible|=1u<<j;
            Check(items[j].checked==trial.Checked(j));
        }
        Dump(menu.controllerRow,focus,visible,items[Label].style.text);
        for (U j=0;j<Group;++j) std::printf("%d",items[j].buttonState);
        std::printf(" ");
        for (U j=Seat;j<Context;++j) std::putchar(Texture(items[j].style.textures[0]));
        std::printf(" ");
        for (const auto& name:queue.Names()) std::putchar(Texture(name));
        queue.ClearPending();
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace skirmishcontrol
int main(int argc,char** argv) {
    return skirmishcontrol::Run<skirmishcontrol::Native>(argc,argv);
}

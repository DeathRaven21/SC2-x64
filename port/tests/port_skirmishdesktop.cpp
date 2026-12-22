#include "skirmishdesktop_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UISceneRadio.h"
extern "C" {
#include <lua.h>
}

namespace skirmishdesktop {
using namespace Moho;
static lua_State* state;
static SkirmishSetup catalog;
struct Native {
    std::shared_ptr<GameSessionManager> session;
    ui::Scene scene;
    ui::SceneRadio toggle;
    SkirmishSetup::Map map;
    ui::Element items[Count];
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    Native() {
        GSMGameData game;
        game.mUnknown24=trial.Positions();
        game.mUnknown80=trial.Capacity();
        game.mUnknown40=trial.HostId();
        game.mSpawn=trial.Spawn();
        for (U j=0;j<8;++j) if (trial.Occupied(j)) {
            GSMPlayerData p;
            p.mId=trial.Account(j);
            p.mUnknown2D=trial.Ready(j);
            p.mUnknown10=19+j;
            p.mUnknown28=static_cast<unsigned char>(j);
            p.mUnknown35=static_cast<unsigned char>(trial.Start(j));
            p.mUnknown2A=trial.Human(j);
            p.mUnknown2B=trial.Observer(j);
            p.mUnknown29=static_cast<unsigned char>(trial.Race(j));
            p.mUnknown34=trial.Any(j);
            p.mUnknown1C=trial.Flag(j);
            p.mUnknown24=trial.TeamId(j);
            p.mUnknown40=trial.Player(j);
            p.mDifficulty=trial.Difficulty(j);
            trial.Options(j,[&](const char* key,const char* value) { p.mUnknown94[key]=value; });
            game.mPlayers.emplace(p.mUnknown28,p);
        }
        if (trial.Host()) session=GameSessionManager::Create(game,19);
        else {
            GSMPlayerData me;
            me.mUnknown10=19;
            session=GameSessionManager::Create();
            session->NotifyJoin(true,0,game,me);
        }
        host.lua=state;
        host.controller=false;
        host.ping=Ping;
        host.showStarts=Highlight;
        host.applyAvatar=[](ui::Element& item,long long id) {
            if (!AvatarRequest(id)) return false;
            item.style.textures[0]="dynamic";
            return true;
        };
        host.refresh=[this](ui::Element& e) { Refresh(U(&e-items),e.enabled); };
        toggle.dispatch=[this](ui::Element& e,const MauiEvent&) { ReadyEvent(U(&e-items));return false; };
        host.readyToggle=&toggle;
        host.session=session.get();
        host.catalog=&catalog;
        host.localize=Localize;
        host.reader=[](lua_State* L,const char* path,const LuaReference* env) {
            Check(!std::strcmp(path,"/lua/common/GameColors.lua") && env->Push());
            lua_getglobal(L,"palette");
            lua_getfield(L,-1,"GameColors");
            lua_setfield(L,-3,"GameColors");
            lua_pop(L,2);
            return true;
        };
        for (U j=0;j<Count;++j) {
            auto& item=items[j];
            item.name=NameOf(j);
            item.visible=trial.Visible(j);
            item.enabled=trial.Enabled(j);
            item.style.text="old";
            item.style.color=0x778899ff;
            scene.AddLayer(item);
        }
        lobby.menu=&scene;
        lobby.localIndex=trial.Selected();
        map.starts.resize(trial.MapSize());
        lobby.map=map.starts.empty()?nullptr:&map;
        lobby.multiplayer=trial.Multiplayer();
    }
    void Display() {
        lobby.RefreshPlayers();
        U visible[8]{},enabled[8]{};
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            if (e.visible) visible[j/32]|=1u<<(j%32);
            if (e.enabled) enabled[j/32]|=1u<<(j%32);
            Status(j,e.style.text,e.style.textures[0],e.style.color,e.checked);
        }
        Values(visible,enabled,Bits(lobby.voiceElapsed));
        for (const auto& entry:lobby.slots) Entry(false,entry.first,entry.second);
        for (const auto& entry:lobby.levels) Entry(true,entry.first,Bits(entry.second));
        Check(!lua_gettop(state));
    }
};
} // namespace skirmishdesktop
int main(int argc,char** argv) {
    using namespace skirmishdesktop;
    Moho::ScriptState vm;
    Check(!vm.Run(script,"@roster"));
    state=vm.Get();
    catalog.Load(vm.Get(),{},Moho::SkirmishSetup::MatchPools{});
    return Run<Native>(argc,argv);
}

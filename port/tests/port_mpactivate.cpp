#include "mpactivate_fixture.h"
#include "../src/moho/MultiplayerSummary.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/DiskBootstrap.h"
#include "../src/moho/BackgroundTask.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace mpactivate {
using namespace Moho;
static void Play(Trial t,lua_State* L) {
    ui::Scene scene;
    ui::Element items[std::size(names)],old;
    old.name="old";
    for (U j=0;j<std::size(names);++j) {
        auto& item=items[j];
        item.name=names[j];
        item.visible=false;
        if (j!=10 || t.Clock()) scene.AddLayer(item);
    }
    int tick=t.Ticks();
    float fraction=t.Fraction();
    ui::Element* focused=t.Focused()?&old:nullptr;
    bool cursor=true,nav=false;
    MultiplayerSummaryHost host;
    host.controller=t.Pad();
    host.lua=L;
    host.hasSession=true;
    host.pauseBlocked=t.Paused();
    host.clock={&tick,&fraction};
    host.navigation=&nav;
    host.cursor=[&](bool enabled) { cursor=enabled; };
    host.hideHud=Hud;
    host.command=Command;
    host.focused=[&] { return focused; };
    host.focus=[&](ui::Element* e) {
        focused=e;
        Focus(e?e->name.c_str():"nil");
    };
    if (t.Dialog()) host.dismissDialog=Dialog;
    if (t.HasJoy()) host.stopVibration=Stop;
    host.localize=Localize;
    host.load=[&](const char*,const char*) { return t.Scene()?&scene:nullptr; };
    host.setText=[](ui::Element& e,const std::string& text) { Write(e.name.c_str(),text.c_str()); };
    MultiplayerSummary summary(host);
    summary.Initialize();
    scene.visible=t.Visible();scene.active=t.Active();
    host.transitions.show=[](ui::Scene&) { Show(); };
    host.transitions.hide=[](ui::Scene&) { Hide(); };
    summary.categories.clear();
    summary.stat=3;
    summary.current=t.Current();
    GSMGameData game;
    game.mUnknown48=t.Map();
    game.mUnknown64=t.Script();
    for (U j=0;j<t.Players();++j) {
        GSMPlayerData data;
        data.mUnknown14=j;
        data.mUnknown1C=0;data.mUnknown29=0;
        data.mUnknown2A=t.Remote(j);
        data.mUnknown2B=t.Observer(j);
        game.mPlayers.emplace(j,data);
        summary.byArmy[j].counters=&summary.scores[j];
    }
    auto manager=GameSessionManager::Create(game,0);
    host.session=manager.get();
    for (bool state:{true,false}) {
        summary.Activate(state);
        unsigned markers=0,flags=0;
        for (U j=0;j<4;++j) markers|=items[6+j].visible<<j;
        for (const auto& [key,value]:summary.profiles) flags|=(1+value)<<(2*key);
        State(summary.Visible(),scene.visible,nav,cursor,summary.stat,markers,flags,items[5].visible);
        if (state) for (U j:{2u,3u}) Write(names[j],items[j].style.textures[0].c_str());
    }
    summary.Shutdown();
}
} // namespace mpactivate

int main(int argc,char** argv) {
    using namespace Moho;
    mpactivate::Scripts scripts;
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    for (auto* root:{"/lua","/maps","/lua/common"})
        DISK_GetFileSystem()->AddSearchPath(scripts.directory.c_str(),root,true);
    int result;
    {
        ScriptState state;
        mpactivate::Check(!state.Run(mpactivate::locale,"@fixture"));
        result=mpactivate::Run(argc,argv,[&](mpactivate::Trial t) {
            mpactivate::Play(t,state.Get());
            mpactivate::Check(lua_gettop(state.Get())==0);
        });
    }
    DISK_SetFileSystem({});
    return result;
}

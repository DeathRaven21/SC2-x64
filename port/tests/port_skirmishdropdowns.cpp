#include "skirmishdropdowns_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/MauiEvent.h"
#include "../src/moho/CustomAIMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishdropdowns {
using namespace Moho;
struct Native {
    ScriptState vm;
    SkirmishSetup setup;
    std::shared_ptr<GameSessionManager> session;
    ui::Scene scene;
    ui::Element items[Count];
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    UICustomAI::Host customHost;
    UICustomAI::Menu custom{customHost};
    Native() {
        Check(!vm.Run(script,"@dropdowns"));
        setup.Load(vm.Get(),{},SkirmishSetup::MatchPools{});
        GSMGameData game;
        game.mUnknown40=trial.Owner();
        for (U j=0;j<4;++j) if (trial.Occupied(j)) {
            GSMPlayerData p;
            p.mUnknown10=19+j;
            p.mUnknown28=static_cast<unsigned char>(j);
            p.mUnknown29=static_cast<unsigned char>(trial.Race(j));
            p.mUnknown2A=trial.Human(j);
            p.mUnknown2B=trial.Observer(j);
            game.mPlayers.emplace(p.mUnknown28,p);
        }
        if (trial.Host()) session=GameSessionManager::Create(game,19);
        else {
            session=GameSessionManager::Create();
            session->NotifyJoin(true,0,game,game.mPlayers.begin()->second);
        }
        host.lua=vm.Get();
        host.session=session.get();
        host.catalog=&setup;
        host.viewWidth=int(trial.Width());
        host.viewHeight=int(trial.Height());
        host.localize=Localize;
        host.showStarts=[&](U id) { Show(id,items[Panel].visible); };
        host.reader=[](lua_State* state,const char* path,const LuaReference* env) {
            Check(!std::strcmp(path,"/lua/common/GameColors.lua") && env->Push());
            lua_getglobal(state,"palette");
            lua_getfield(state,-1,"GameColors");
            lua_setfield(state,-3,"GameColors");
            lua_pop(state,2);
            return true;
        };
        host.customAI=&custom;
        custom.open=trial.CustomVisible();
        customHost.load=[&](const char*,const char*) -> ui::Scene* {
            Custom(custom.slot);
            return nullptr;
        };
        lobby.menu=&scene;
        lobby.localIndex=41;
        for (U j=0;j<Count;++j) {
            auto& e=items[j];
            e.name=trial.Name(j);
            e.visible=trial.Visible(j);
            e.userData=-11;
            e.rect={int(trial.Left(j)),int(trial.Top(j)),int(trial.Right(j)),int(trial.Bottom(j))};
            if (trial.Has(j)) scene.AddLayer(e);
        }
        lobby.playerList.Append("stale");
        lobby.playerList.first=1;
        lobby.playerList.selected=4;
    }
    void Toggle() {
        constexpr SkirmishAction handlers[]{SkirmishAction::AIToggle,SkirmishAction::TeamToggle,
            SkirmishAction::ColorToggle,SkirmishAction::FactionToggle};
        MauiEvent event;
        event.keyCode=trial.Key();
        bool result=lobby.Dispatch(handlers[trial.Choice()],items[Source],event,trial.Argument());
        U visible=0;
        for (U j=0;j<Count;++j) if (items[j].visible) visible|=1u<<j;
        auto rect=items[Panel].rect;
        State(result,visible,items[Panel].userData,rect.x0,rect.y0,rect.x1,rect.y1,
              lobby.localIndex,lobby.playerList.selected,lobby.playerList.first);
        for (auto& text:lobby.playerList.items) Field(text.c_str());
        for (U j=Swatch;j<Count;++j) Field(items[j].style.textures[0].c_str());
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace skirmishdropdowns
int main(int argc,char** argv) {
    return skirmishdropdowns::Run<skirmishdropdowns::Native>(argc,argv);
}

#include "skirmishai_fixture.h"
#include "../src/moho/SkirmishPlayerMenu.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/CustomAIMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishai {
using namespace Moho;
static void Print(const GSMPlayerData& p) {
    Player(p.mUnknown10,p.mUnknown24,p.mUnknown28,p.mUnknown29,p.mUnknown35,p.mUnknown1C,
           p.mUnknown34,p.mUnknown2A,p.mUnknown40.c_str(),p.mDifficulty.c_str());
}
struct Native {
    ScriptState vm;
    SkirmishSetup setup;
    ui::Scene scene;
    std::shared_ptr<GameSessionManager> session;
    SkirmishMenuHost host;
    SkirmishMenu lobby{host};
    SkirmishPlayerMenuHost popupHost;
    SkirmishPlayerMenu popup{popupHost};
    UICustomAI::Host customHost;
    UICustomAI::Menu custom{customHost};
    Native() {
        Check(!vm.Run(script,"@ai"));
        setup.Load(vm.Get(),{},SkirmishSetup::MatchPools{});
        GSMGameData game;
        game.mUnknown80=static_cast<unsigned char>(trial.Capacity());
        for (U j=0;j<trial.Count();++j) {
            GSMPlayerData p;
            p.mUnknown10=trial.Id(j);
            p.mUnknown28=p.mUnknown35=static_cast<unsigned char>(j);
            p.mUnknown1C=p.mUnknown20=int(j);
            p.mUnknown2B=trial.Observer(j);
            p.mUnknown2A=trial.Human(j);
            if (p.mUnknown2A) ++game.mUnknown25;
            game.mPlayers.emplace(p.mUnknown28,p);
        }
        if (trial.Host()) session=GameSessionManager::Create(game,19);
        else {
            session=GameSessionManager::Create();
            session->NotifyJoin(true,0,game,game.mPlayers.begin()->second);
        }
        host.lua=vm.Get();
        host.controller=trial.Controller();
        host.session=session.get();
        host.catalog=&setup;
        host.random=Random;
        host.reader=[](lua_State* state,const char* path,const LuaReference* env) {
            Check(!std::strcmp(path,"/lua/common/GameColors.lua") && env->Push());
            lua_getglobal(state,"palette");
            lua_getfield(state,-1,"GameColors");
            lua_setfield(state,-3,"GameColors");
            lua_pop(state,2);
            return true;
        };
        host.selectionSound=Cue;
        host.submitPlayer=[](const GSMPlayerData& p) { std::printf(" submit");Print(p); };
        host.showStarts=ShowStarts;
        host.playerOptions=&popup;
        popupHost.controller=true;
        popupHost.skirmish=&lobby;
        popupHost.load=[&](const char*,const char*) { return &scene; };
        popupHost.display=[&] { Popup(popup.mode,popup.added);Print(popup.player); };
        host.customAI=&custom;
        custom.open=trial.CustomVisible();
        customHost.load=[&](const char*,const char*) -> ui::Scene* {
            Custom(custom.slot);
            return nullptr;
        };
        lobby.localIndex=trial.Selected();
        lobby.names.Load(vm.Get());
    }
    void Open(int seat) { lobby.OpenPlayer(seat); }
    void Change(int seat,int value) { lobby.SetAI(seat,value); }
    void Dump() {
        GSMGameData game;
        session->ReadGame(game);
        State(lobby.localIndex,game.mUnknown28,game.mUnknown25,U(game.mPlayers.size()));
        for (const auto& entry:game.mPlayers) Print(entry.second);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace skirmishai
int main(int argc,char** argv) {
    return skirmishai::Run<skirmishai::Native>(argc,argv);
}

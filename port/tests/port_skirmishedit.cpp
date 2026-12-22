#include "skirmishedit_fixture.h"
#include "../src/moho/SkirmishPlayerMenu.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace skirmishedit {
using namespace Moho;
struct Native {
    ScriptState vm;
    SkirmishSetup setup;
    ui::Scene scene;
    ui::Element color,selected;
    SkirmishMenuHost lobbyHost;
    SkirmishMenu lobby{lobbyHost};
    SkirmishPlayerMenuHost host;
    SkirmishPlayerMenu menu{host};
    std::shared_ptr<GameSessionManager> session;
    Native() {
        Check(!vm.Run(script,"@player"));
        setup.Load(vm.Get(),{},SkirmishSetup::MatchPools{});
        GSMGameData game;
        for (U j=0;j<trial.Count();++j) {
            GSMPlayerData p;
            p.mUnknown10=30+j;
            p.mUnknown1C=trial.Used(j);
            p.mUnknown2B=(j&1)!=0;
            game.mPlayers.emplace(static_cast<unsigned char>(j),p);
        }
        session=GameSessionManager::Create(game,30);
        lobbyHost.session=session.get();
        lobbyHost.lua=vm.Get();
        lobbyHost.catalog=&setup;
        lobbyHost.random=Random;
        lobbyHost.reader=[](lua_State* state,const char* path,const LuaReference* env) {
            Check(!std::strcmp(path,"/lua/common/GameColors.lua") && env->Push());
            lua_getglobal(state,trial.Palette());
            lua_getfield(state,-1,"GameColors");
            lua_setfield(state,-3,"GameColors");
            lua_pop(state,2);
            return true;
        };
        lobby.names.Load(vm.Get());
        host.skirmish=&lobby;
        host.display=[&] {
            auto& p=menu.player;
            State(p.mUnknown24,p.mUnknown29,p.mUnknown34,p.mUnknown40.c_str(),
                  p.mUnknown1C,p.mUnknown20,p.mDifficulty.c_str());
        };
        menu.menu=&scene;
        color.name="color03";
        color.userData=int(trial.Color());
        if (trial.HasColor()) scene.AddLayer(color);
        auto& p=menu.player;
        p.mUnknown10=30;
        p.mUnknown24=trial.Team();
        p.mUnknown29=static_cast<unsigned char>(trial.Faction());
        p.mUnknown34=trial.Any();
        p.mUnknown2A=trial.Human();
        p.mUnknown1C=77;
        p.mUnknown20=78;
        p.mUnknown40="Initial";
        p.mDifficulty=trial.Difficulty();
    }
    void Cycle(int row,bool reverse) {
        menu.selected=row<0?nullptr:&selected;
        selected.selectionIndex=row;
        menu.Cycle(reverse);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace skirmishedit
int main(int argc,char** argv) {
    return skirmishedit::Run<skirmishedit::Native>(argc,argv);
}

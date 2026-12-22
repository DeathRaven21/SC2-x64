#include "customaiplayer_fixture.h"
#include "../src/moho/CustomAIPlayer.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace customaiplayer {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    ScriptState vm;
    Native() { Check(!vm.Run(setup,"@setup")); }
    void Test(Case t) {
        GSMGameData game;
        for (U j=0;j<t.Count();++j) {
            auto& player=game.mPlayers.emplace(j,GSMPlayerData{})->second;
            player.mUnknown10=t.Id(j);
            player.mUnknown1C=int(t.Color(j));
            player.mUnknown2B=t.Skip(j);
        }
        GameSessionManager session(game,0);
        Check(!vm.Run(t.Init(),"@palette"));
        U reads=0;
        ScriptReader reader=[&](lua_State* state,const char* name,const LuaReference* ref) {
            Check(state==vm.Get() && !std::strcmp(name,"/lua/common/GameColors.lua"));
            ++reads;
            if (!t.Available()) return false;
            Check(ref->Push());
            lua_getglobal(state,"palette");
            lua_getfield(state,-1,"GameColors");
            lua_setfield(state,-3,"GameColors");
            lua_pop(state,2);
            return true;
        };
        U id=NextPlayerIndex(game);
        U count=FactionColors(vm.Get(),t.Faction(),reader);
        U color=NextColor(session,vm.Get(),t.Faction(),reader);
        Check(!lua_gettop(vm.Get()));
        Result(t.i,id,count,color,reads);
    }
};
} // namespace customaiplayer

int main(int argc,char** argv) { return customaiplayer::Run<customaiplayer::Native>(argc,argv); }
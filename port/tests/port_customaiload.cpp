#include "customaidefs_native.h"
#include "customaiload_fixture.h"
#include "../src/moho/GameSessionManager.h"

namespace customaiload {
using namespace Moho;
struct Native : customaidefs::NativeDefs {
    void Lookup(Case t) {
        GSMGameData game;
        for (U j=0;j<t.Count();++j) {
            auto& player=game.mPlayers.emplace(t.Key(j),GSMPlayerData{})->second;
            player.mUnknown10=j;
            player.mUnknown28=t.PlayerSlot(j);
            player.mDifficulty=t.Difficulty(j);
            player.mUnknown94=t.Config();
        }
        GameSessionManager session(game,0);
        GSMPlayerData player;
        player.mUnknown10=123;
        bool found=UICustomAI::ReadSlot(session,t.Slot(),player);
        Player(found,player.mUnknown10,player.mUnknown28,player.mDifficulty,U(player.mUnknown94.size()));
        if (found) Check(player.mUnknown94==t.Config());
    }
    void Load(Case t) {
        Setup(t);
        if (t.FromPlayer()) {
            GSMPlayerData player;
            player.mDifficulty=t.Difficulty(0);
            if (t.Settings()) player.mUnknown94=t.Config();
            menu.LoadPlayer(player);
        } else menu.LoadSettings(t.Config());
    }
};
} // namespace customaiload

int main(int argc,char** argv) { return customaiload::Run<customaiload::Native>(argc,argv); }
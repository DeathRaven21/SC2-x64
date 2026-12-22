#pragma once
#include "customaidefs_native.h"
#include "customaisave_fixture.h"
#include "../src/moho/CustomAILobby.h"
#include "../src/moho/GameSessionManager.h"

namespace customaisave {
using namespace Moho;
using namespace Moho::UICustomAI;
inline GSMGameData Data(Trial t,bool opening) {
    GSMGameData game;
    game.mUnknown80=static_cast<unsigned char>(t.Limit());
    for (U j=0;j<t.Count();++j) {
        auto& p=game.mPlayers.emplace(t.Key(j),GSMPlayerData{})->second;
        p.mUnknown10=100+j;
        p.mUnknown28=t.PlayerSlot(j);
        p.mDifficulty=t.Difficulty(j);
        p.mUnknown94=opening?(t.Settings()?t.Config():Values{}):Values{{"old","discarded"}};
        p.mUnknown35=static_cast<unsigned char>(t.Group(j));
        p.mUnknown2B=t.Inactive(j);
        p.mUnknown1C=int(j);
    }
    return game;
}
inline void Player(const GSMPlayerData& p) {
    Record(p.mUnknown10,p.mUnknown1C,p.mUnknown20,p.mUnknown24,p.mUnknown28,p.mUnknown29,p.mUnknown2A,
           p.mUnknown2B,p.mUnknown34,p.mUnknown35,p.mUnknown40,p.mDifficulty,p.mUnknown94);
}
struct Session {
    GameSessionManager session;
    Lobby lobby;
    Session(Trial t,bool opening=false) : session(Data(t,opening),t.Local()) {
        lobby.session=&session;
        for (auto* name:names) lobby.names.Group(0)[name]=false;
        lobby.random=Random;
        lobby.reader=[](lua_State*,const char* path,const LuaReference*) {
            Check(!std::strcmp(path,"/lua/common/GameColors.lua"));Palette();return false;
        };
        lobby.sessionValue=[&](auto& s) { Check(&s==&session);return SessionValue(); };
        lobby.markSlot=[&](auto& s,unsigned char slot) { Check(&s==&session);Mark(slot); };
        lobby.addPlayer=[&](auto& s,GSMPlayerData& p,unsigned& out) {
            Check(&s==&session);
            Player(p);
            p.mUnknown35=3;
            out=0x100;
            return Add();
        };
        lobby.submitPlayer=[&](auto& s,const GSMPlayerData& p,unsigned id) {
            Check(&s==&session);Player(p);Submit(id);
        };
    }
};
struct Native : customaidefs::NativeDefs {
    void Test(Trial t) {
        Session session(t);
        host.lobby=&session.lobby;
        Setup(t);
        menu.slot=t.Slot();
        menu.settings={{"keep","until success"}};
        if (t.UseSettings()) menu.LoadSettings(t.Config());
        else menu.LoadDefinitions(ECustomAIDiff(t.Level()));
        menu.Save();
        Map(menu.settings);
        Check(!lua_gettop(host.lua));
        host.lobby=nullptr;
    }
};
} // namespace customaisave
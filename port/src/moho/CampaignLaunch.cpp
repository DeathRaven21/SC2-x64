#include "CampaignGameData.h"
#include "GameSessionManager.h"
#include "LuaTable.h"
#include "gpg/ByteString.h"
#include "gpg/Time.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
gpg::ByteString Scenario(const char* operation) {
    return gpg::ByteString::Formatted("/maps/%s/%s_scenario.lua",operation,operation);
}
unsigned ElapsedTicks() {
    const auto* start=gpg::time::GetStartTicks();
    return unsigned(gpg::time::GetTicks())-unsigned(*start);
}
} // namespace

void CampaignMenu::RememberMission() {
    if (!host.preference) return;
    const auto root=host.preference("profile");
    const auto selected=ProfileAt(root);
    if (!LuaIsTable(selected)) return;
    selected.Push();
    auto* L=selected.State();
    // The LuaPlus setters write directly even if the profile has __newindex.
    lua_pushliteral(L,"LastCampaign");lua_pushstring(L,faction.c_str());lua_rawset(L,-3);
    lua_pushliteral(L,"LastScenario");lua_pushstring(L,operation.c_str());lua_rawset(L,-3);
    lua_pushliteral(L,"LastDifficulty");lua_pushinteger(L,difficulty);lua_rawset(L,-3);
    lua_pushliteral(L,"NoNis");lua_pushboolean(L,skipNIS);lua_rawset(L,-3);
    lua_pop(L,1);

    auto& services=host.game;
    if (services.storePreference) services.storePreference("profile",root);
    if (services.updateProfile) services.updateProfile();
    if (services.flushPreferences) services.flushPreferences();
}

void CampaignMenu::RequestLaunch() {
    if (host.launch) host.launch();
    else Launch();
}

bool CampaignMenu::Launch() {
    Activate(false);
    auto& services=host.game;
    if (services.frontend) *services.frontend=false;
    if (host.focus) host.focus(nullptr);
    RememberMission();

    GSMGameData game;
    if (!campaign::PrepareGame(host,game,operation,difficulty,skipNIS)) return false;
    if (!CurrentSession()) return false;
    GSMPlayerData player=host.session->LocalPlayer();
    if (faction=="Tutorial" || faction=="UEF") player.mUnknown29=0;
    else if (faction=="Cybran") player.mUnknown29=1;
    else if (faction=="Illuminate") player.mUnknown29=2;

    if (!CurrentSession() || !services.submitGame) return false;
    services.submitGame(*host.session,game,host.session->LocalPlayer().mUnknown10);
    if (!CurrentSession() || !services.submitPlayer) return false;
    services.submitPlayer(*host.session,player,host.session->LocalPlayer().mUnknown10);
    return CurrentSession() && services.start && services.start(*host.session,false);
}

bool campaign::PrepareGame(CampaignHost& host,GSMGameData& game,const std::string& operation,
                           int difficulty,bool skipNIS) {
    auto& services=host.game;
    if (!Current(host)) {
        if (!services.openSession) return false;
        const auto scenario=Scenario(operation.c_str());
        auto* created=services.openSession(operation.c_str(),scenario.Text());
        if (!created) return false;
        host.session=created;
    }
    if (!Current(host)) return false;

    host.session->ReadGame(game);
    game.mUnknownD0=true;
    game.mUnknown84="Campaign";
    game.mUnknownDC=true;
    game.mUnknown40=0;
    game.mUnknown24=1;
    game.mUnknownD1=false;
    game.mUnknownBC=services.elapsedTicks?services.elapsedTicks():ElapsedTicks();
    game.mUnknown48=operation.c_str();
    game.mUnknown64=Scenario(operation.c_str()).Text();
    game.mUnknownD4=-1;
    game.mUnknownDD=true;
    game.mUnknown14=3;
    game.mUnknown158=difficulty;
    game.mUnknown15C=skipNIS;
    return true;
}
} // namespace Moho

#include "RankedMenu.h"
#include "GSMGameData.h"
#include "GameTime.h"
#include "ScenarioPath.h"
#include "SharedRandom.h"
#include "SkirmishSetup.h"
#include "gpg/Str.h"

namespace Moho {
bool RankedMenu::BuildRequest(GSMGameData& game,RankedRequest& request) {
    if (!faction || !mode) return false;
    if (host.dlcEnabled && *host.dlcEnabled && host.activateMods) host.activateMods();
    if (host.loadSetup) host.loadSetup(true,host.dlcEnabled && *host.dlcEnabled);
    if (!host.catalog) return false;
    auto& rng=host.random?*host.random:SharedRandom::Get();
    SkirmishSetup::Map selected;
    if (!host.catalog->RandomMap(tab==0?1:2,selected,rng)) return false;
    game.mUnknownD0=false;
    game.mUnknown84="Matchmaking Lobby";
    game.mUnknown44=1000;
    game.mUnknownDC=false;
    game.mUnknown40=0;
    game.mUnknown24=2;
    game.mUnknownD1=true;
    game.mUnknownBC=host.ticks?host.ticks():unsigned(GameTicks());
    game.mUnknown48=selected.id.c_str();
    game.mUnknown64=ScenarioPath(game.mUnknown48);
    game.mUnknownD4=99;
    game.mUnknownDD=false;
    game.mUnknown154=false;
    game.mUnknown14=3;
    game.mVictory=mode==1?"demoralization":"domination";
    game.mUnknown1B7=host.dlcEnabled && *host.dlcEnabled;
    if (host.setMode) host.setMode(3);
    if (faction==4) faction=int(rng.Integer(1,4));
    request.faction=faction==1?0:faction==2?1:2;
    request.mode=tab==0?0:mode==1?1:2;
    request.challenge=challenge;
    return true;
}

bool RankedMenu::Request() {
    GSMGameData game;
    RankedRequest request;
    if (!BuildRequest(game,request) || !host.findGame || !host.findGame(game,request)) return false;
    Enable(find,false);
    Enable(cancel,false);
    EnableGroups(false);
    if (challengeGroup) challengeGroup->SetVisible(false);
    if (search) search->SetVisible(true);
    if (range) range->SetVisible(tab==0);
    if (options) options->SetVisible(false);
    if (cancelFind) cancelFind->SetVisible(true);
    return true;
}

std::string RankedMenu::Text(const char* name) const {
    return host.localize?host.localize("pc_matchmaking_messages",name):std::string(name);
}

bool RankedMenu::Status(GameSessionManager* session,int state,const RankedRatings& values) {
    if (session && host.watchMatch) host.watchMatch(session,[this] { Matched(); });
    if (host.session) *host.session=session;
    if (state==4) {
        if (message) message->style.text=Text("starting");
        if (cancelFind) cancelFind->SetVisible(false);
        if (range) range->SetVisible(false);
    } else if (state>=0 && state<=3) {
        const bool available=host.hasAvatar && host.hasAvatar();
        if (avatar) {
            avatar->SetVisible(available);
            if (available && host.applyAvatar) host.applyAvatar(*avatar);
        }
        if (player) player->style.text=host.displayName?host.displayName():"";
        if (!tab) {
            if (rating) rating->style.text=values.player?
                gpg::STR_Printf(Text("your_rating").c_str(),unsigned(values.player)):
                gpg::STR_Printf(Text("your_rating_loading").c_str());
            if (low) low->style.text=std::to_string(values.low);
            if (high) high->style.text=std::to_string(values.high);
        } else {
            if (low) low->style.text=Text("matchmaking_any");
            if (high) high->style.text=Text("matchmaking_any");
            if (rating) rating->style.text.clear();
        }
        if (message) message->style.text=gpg::STR_Printf(Text("searching").c_str(),
                                                         unsigned(values.low),unsigned(values.high));
        if (cancelFind) cancelFind->SetVisible(true);
        if (!tab && range) range->SetVisible(true);
    } else {
        if (host.cancelMatch) host.cancelMatch();
        if (message) message->style.text=Text("server_error");
        if (cancelFind) cancelFind->SetVisible(true);
    }
    return true;
}

void RankedMenu::Matched() {
    Reset();
    Activate(false);
    if (host.transitioning) *host.transitioning=false;
    if (host.controller && host.focus) host.focus(nullptr);
    if (host.watchReady) host.watchReady();
}
} // namespace Moho

#pragma once
#include "GameSessionManager.h"
#include "MainMenu.h"
#include "MauiEvent.h"
#include "RankedMenu.h"
#include "ScriptState.h"
#include "SharedRandom.h"
#include "SkirmishSetup.h"
#include "SteamLobbyProvider.h"
#include "SteamMatchMenus.h"
#include "SteamPlayerStats.h"
#include "skirmishmaps_fixture.h"
#include <cstdio>
#include <cstdlib>

namespace steammenus {
using namespace Moho;
inline void Verify(bool result,int line) {
    if (!result) {
        std::fprintf(stderr,"match menus check failed on line %d\n",line);
        std::abort();
    }
}
#define MENU_CHECK(result) Verify((result),__LINE__)

// Use a real local lobby owner, provider and both controllers. The only
// platform responses are synthetic IDs, player stats and a game catalog.
inline void CheckRoutes(SteamPlayerStats& stats) {
    ScriptState vm;
    MENU_CHECK(!vm.Run(skirmishmaps::script,"@menus") && !vm.Run("seed=0","@case"));
    SkirmishSetup maps;
    SkirmishSetup::MatchPools pools;
    pools.ids[0].insert("arena_1");
    pools.ids[1].insert("arena_2");
    maps.Load(vm.Get(),skirmishmaps::Paths(),pools);
    SharedRandom random(0,197);
    stats.SetInteger(0xad,0);
    stats.SetInteger(0xae,0);
    stats.SetFloat(101,1450.75f);
    stats.SetFloat(178,755.0f);
    MainMenuHost quick;
    RankedMenuHost host;
    auto main=std::make_shared<MainMenu>(quick);
    auto ranked=std::make_shared<RankedMenu>(host);
    auto session=GameSessionManager::Create(GSMGameData{},0);
    GameSessionManager *quickGame=nullptr,*rankedGame=nullptr;
    bool allowed=true;
    unsigned joined=0,watch=0,exits=0,previous=0,oldNotices=0,replacement=0;
    MainMenuDialog dialog;
    quick.dialog=[&](const MainMenuDialog& v) { dialog=v; };
    quick.catalogReady=host.catalogReady=true;
    quick.catalog=host.catalog=&maps;
    quick.ticks=host.ticks=[] { return 1234u; };
    quick.lastScenario=[] { return "arena_1"; };
    quick.session=&quickGame;
    quick.skirmish=[&](int kind,bool) { MENU_CHECK(kind==2);++joined; };
    host.random=&random;
    host.session=&rankedGame;
    host.watchMatch=[&](auto* s,auto) { MENU_CHECK(s==session.get());++watch; };
    host.localize=[](const char*,const char* name) {
        if (std::string(name)=="your_rating") return std::string("rating %u");
        if (std::string(name)=="searching") return std::string("find %u %u");
        return std::string(name);
    };
    ui::Scene scene;
    ui::Element action,message,rating,minimum,maximum,range,search;
    auto add=[&](ui::Element& e,const char* name) { e.name=name;scene.AddLayer(e); };
    add(message,"match_message");
    add(rating,"player_rating");
    add(minimum,"min_rating_val");
    add(maximum,"max_rating_val");
    add(range,"g_rating_range");
    add(search,"searching_dialog");
    host.load=[&](const char*,const char*) { return &scene; };
    host.bind=[](const char*,RankedAction) {};
    host.unbind=host.remove=[](const char*) {};
    ranked->Initialize();
    ranked->Reset();
    action.enabled=true;
    MauiEvent click;
    click.keyCode=1;
    auto dispatch=[&](RankedAction a) { return ranked->Dispatch(a,action,click); };

    SteamConnObject::Services s;
    s.initialize=s.subscribed=[] { return true; };
    s.games.allowMultiplayer=[&] { return allowed; };
    s.friends.localUser=[] { return 75u; };
    s.friends.persona=[](auto) { return "Local player"; };
    s.playerStats=[&] { return &stats; };
    s.requestExit=[&](int reason,bool force) { MENU_CHECK(reason==2 && !force);++exits; };
    s.match=[&](auto*,unsigned,const auto&) { ++oldNotices; };
    quick.quickMatch=[&](const auto&) { ++previous; };
    quick.cancelQuickMatch=[&] { ++previous; };
    host.findGame=[&](const auto&,const auto&) { ++previous;return true; };
    host.cancelMatch=[&] { ++previous; };
    host.adjustRange=[&](bool) { ++previous; };
    auto bindings=std::make_unique<SteamMatchMenus>(quick,main,host,ranked);
    GSMLobby::Factories factories;
    factories.steamForLink=bindings->Factory(s);
    GSMLobby lobby(factories);
    auto active=[&] {
        auto* provider=dynamic_cast<SteamLobbyProvider*>(lobby.Steam());
        MENU_CHECK(provider && provider->HasProfile());
        return provider->Owner().lock();
    };
    auto owner=active();
    MENU_CHECK(owner && dispatch(RankedAction::Cybran) && dispatch(RankedAction::Challenge));
    allowed=false;
    MENU_CHECK(!dispatch(RankedAction::Request) && !search.visible);
    allowed=true;
    MENU_CHECK(dispatch(RankedAction::Request) && search.visible && range.visible);
    const auto game=owner->PendingMatch();
    const auto state=owner->Snapshot();
    MENU_CHECK(state.kind==2 && !state.ladder && state.flag200 && state.faction==1);
    MENU_CHECK(game.mUnknown48=="arena_1" && game.mUnknownBC==1234 && game.mUnknown1A5);
    MENU_CHECK(rating.style.text=="rating 1450" && message.style.text=="find 1418 1482");
    MENU_CHECK(minimum.style.text=="1418" && maximum.style.text=="1482");
    MENU_CHECK(dispatch(RankedAction::Increase) && owner->Snapshot().range==40);
    MENU_CHECK(dispatch(RankedAction::Decrease) && owner->Snapshot().range==32);
    // A rejected quick request cannot redirect a pending ranked result.
    quick.quickMatch(game);
    MENU_CHECK(owner->JoinLobby(false,0,1,2) && owner->Joined(session.get()));
    MENU_CHECK(message.style.text=="starting" && rankedGame==session.get() && watch==1);
    MENU_CHECK(!range.visible && !quickGame && !joined && !previous && !oldNotices);
    MENU_CHECK(dispatch(RankedAction::CancelMatch) && exits==1 && !search.visible);
    owner->Close();

    MENU_CHECK(main->Dispatch(MainMenuAction::QuickMatch,click,nullptr,{}));
    auto pending=owner->PendingMatch();
    MENU_CHECK(pending.mUnknown84=="Quick Match" && pending.mUnknown24==8 && !pending.mUnknown1A5);
    MENU_CHECK(pending.mUnknown48=="arena_1" && pending.mUnknown1A0==4 && pending.mUnknownBC==1234);
    MENU_CHECK(owner->Snapshot().kind==1 && dialog.confirm);
    MENU_CHECK(!host.findGame(game,{}));
    MENU_CHECK(owner->JoinLobby(false,0,2,3) && owner->Joined(session.get()));
    MENU_CHECK(!quickGame && !joined);
    main->Update();
    MENU_CHECK(quickGame==session.get() && joined==1 && watch==1);
    dialog.confirm();
    MENU_CHECK(exits==2 && !oldNotices);
    owner->Close();

    // Old notices fall back to their prior handler after provider replacement.
    lobby.ReleaseSteam();
    lobby.StartSteam();
    auto next=active();
    MENU_CHECK(next && next!=owner && owner->StartQuickMatch(game,{}));
    MENU_CHECK(oldNotices==1 && next->Snapshot().state==0);
    MENU_CHECK(dispatch(RankedAction::Unranked) && dispatch(RankedAction::Illuminate));
    MENU_CHECK(dispatch(RankedAction::Supremacy) && dispatch(RankedAction::Request));
    MENU_CHECK(next->Snapshot().ladder==2 && next->Snapshot().faction==2);
    MENU_CHECK(next->PendingMatch().mUnknown48=="arena_2" && !next->PendingMatch().mUnknown1A5);
    MENU_CHECK(!range.visible && minimum.style.text=="matchmaking_any");
    next->Close();
    ranked->Shutdown();
    ranked.reset();
    MENU_CHECK(next->StartRanked(game,{}) && oldNotices==2);
    next->Close();
    auto retained=host.findGame;
    host.adjustRange=[&](bool) { ++replacement; };
    bindings.reset();
    quick.quickMatch(game);
    quick.cancelQuickMatch();
    MENU_CHECK(host.findGame(game,{}) && retained(game,{}));
    host.cancelMatch();
    host.adjustRange(true);
    MENU_CHECK(previous==5 && replacement==1);
    MENU_CHECK(next->StartQuickMatch(game,{}) && oldNotices==3);
    lobby.ReleaseSteam();
    lobby.StartSteam();
    MENU_CHECK(active()->StartQuickMatch(game,{}) && oldNotices==4);
}
#undef MENU_CHECK
} // namespace steammenus

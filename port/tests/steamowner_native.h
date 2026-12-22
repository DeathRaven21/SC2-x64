#pragma once
#include "SteamConnObject.h"
#include "asyncnetwork_native.h"
#include "steamowner_fixture.h"
#include "gpg/Log.h"

namespace steamowner {
using namespace Moho;
struct Runtime : gpg::LogTarget {
    Trial& t;
    asyncnetwork::Queue scheduler;
    explicit Runtime(Trial& trial):t(trial) { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::printf(" [%s]",text.c_str());
    }
    SteamConnObject::Services Services() {
        SteamConnObject::Services s;
        s.watch=[](auto& target,Id request,bool active) {
            Watch(target.Id(),target.Size(),target.Server(),request,active);
        };
        s.games.watchData=[](auto&,bool active) { Watch(505,16,false,0,active); };
        s.friends.localUser=[this] { return t.User(); };
        s.friends.persona=[this](Id id) { return t.Name(id); };
        s.friends.gamePlayed=[this](Id id,FriendFinder::Session& game) {
            return t.Played(id,game.lobby);
        };
        s.monitor=scheduler.Services();
        s.ticks=[this] { return t.Ticks(); };
        s.directory=Trial::Directory;
        s.showError=Trial::Error;
        s.initialize=[this] { return t.Init(); };
        s.shutdown=Trial::Shutdown;
        s.monitorEnabled=[this] { return t.Monitor(); };
        s.subscribed=[this] { return t.Subscription(); };
        s.subscriptionDenied=Trial::Denied;
        s.installed=[this](U app) { return t.Installed(app); };
        s.warningHook=Trial::Warning;
        s.numberOfPlayers=[this] { return t.Players(); };
        s.leaveLobby=Trial::Leave;
        s.createStats=Trial::Stats;
        s.createAchievements=Trial::Achievements;
        s.createLeaderboards=Trial::Boards;
        s.shutdownVoice=Trial::Voice;
        return s;
    }
};
} // namespace steamowner

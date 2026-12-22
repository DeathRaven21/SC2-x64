#include "FrontendSaveBinding.h"
#include "FrontendHosting.h"
#include "GSMConnection.h"
#include "SessionExit.h"
#include "UIFrontEnd.h"
#include "frontlaunch_fixture.h"

namespace frontlaunch {
using namespace Moho;
struct Native {
    UIFrontEnd front;
    FrontendHostingServices services;
    SessionPhase phase;
    SessionExit exit{phase};
    std::shared_ptr<GSMConnection> connection=std::make_shared<GSMConnection>();
    Native() {
        front.SetActive(true);
        services.controller=Controller();
        services.player.platform=Platform();
        services.player.userID=[] { return 0u; };
        services.player.displayName=[](auto) { return Name(); };
        services.elapsedTicks=Ticks;
        services.activateMain=[](bool visible) { Main(visible); };
        services.focus=[](ui::Element* e) { Check(!e);Focus(); };
        services.transport=std::make_shared<GameSessionManager::Transport>();
        services.transport->connection=connection;
        exit.reset=EndSession;
    }
    void VerifySave() {
        UIFrontEnd menu;
        FrontendHostingServices local;
        local.player=services.player;
        local.elapsedTicks=Ticks;
        SessionPhase phase;
        SessionExit exit(phase);
        SessionLaunchQueue queue(phase);
        SavedGameSession save(queue);
        FrontendHosting setup(menu,local);
        if (Reject()) local.transport->connection.reset();
        U calls=0;
        auto original=GameSessionManager::Create();
        save.scenario=[&](const char*,const char*,GameSessionManager*,bool) { ++calls; };
        save.currentManager=[&] { ++calls;return original; };
        save.load=[](const std::string& path,lua_State* state) {
            Check(path==Scenario() && !state);
            SavedGameLaunch data;
            data.mName=Id();
            data.mLocalIndex=trial%8;
            if (Existing()) {
                auto& saved=data.mManager.emplace();
                saved.mIndex=data.mLocalIndex;
                saved.mGame.mUnknown84="preserved title";
                saved.mGame.mUnknownDD=!Prepared();
            }
            return data;
        };
        std::weak_ptr<GameSessionManager> selected;
        {
            FrontendSaveBinding binding(save,setup,menu,exit);
            {
                FrontendSaveBinding nested(save,setup,menu,exit);
                Check(!save.currentManager());
            }
            std::string error,detail;
            Check(save.Launch(Scenario(),nullptr,error,detail) && !calls && exit.Done()==1);
            auto launch=queue.Take();
            Check(launch && phase.phase==1 && launch->mLocalIndex==trial%8 && launch->mName==Id());
            Check(bool(launch->mManager)==(Existing() || !Reject()));
            if (Reject()) Check(!menu.sessions->Stored() && !save.currentManager());
            else {
                Check(save.currentManager()==launch->mManager && launch->mManager);
                auto info=launch->mManager->CopyGame();
                if (Existing()) Check(info->mUnknown84=="preserved title" && info->mUnknownDD==!Prepared());
                else Check(info->mUnknown48=="scenario" && info->mUnknown64==Scenario());
                auto listeners=launch->mManager->Listeners(GameSessionManager::Event::GameEnded).size();
                Check(listeners==(Prepared()?2u:1u));
                selected=launch->mManager;
                menu.sessions->Close();
                Check(!save.currentManager() && !selected.expired());
            }
        }
        Check(selected.expired() && !calls && save.currentManager()==original);
        save.scenario("test","",nullptr,false);
        Check(calls==2);
    }
    void Start() {
        VerifySave();
        FrontendHosting setup(front,services);
        auto existing=Existing()?GameSessionManager::Create():nullptr;
        if (Reject()) services.transport->connection.reset();
        bool result=Prepared()?setup.StartPrepared(exit,std::move(existing))
                              :setup.StartOffline(exit,Id(),Scenario(),std::move(existing));
        auto* actor=front.sessions->Stored();
        Check(result==!Reject() && actor==front.sessions->Current() && exit.Done()==1);
        if (actor && !Existing()) {
            auto game=actor->CopyGame();
            Check(game->mPlayers.size()==1);
            auto& p=game->mPlayers.begin()->second;
            Dump(game->mUnknown84.c_str(),game->mUnknown48.c_str(),game->mUnknown64.c_str(),
                 game->mUnknown44,game->mUnknown24,game->mUnknownBC,game->mUnknownD4,game->mUnknownDD,
                 p.mUnknown40.c_str(),p.mUnknown10,p.mUnknown2A,p.mUnknown2D);
        }
        State(result,front.Active(),actor,connection->Mode(),
              actor?U(actor->Listeners(GameSessionManager::Event::GameEnded).size()):0u);
        if (actor && Detach()) Check(connection->Detach(actor));
    }
    void Event() {
        auto& flags=*services.summary;
        if (auto* actor=front.sessions->Stored()) actor->NotifyGameEnded();
        Flags(flags.gameEnded,flags.pending);
        flags.pending=false;
    }
};
} // namespace frontlaunch
int main(int argc,char** argv) { return frontlaunch::Run<frontlaunch::Native>(argc,argv); }

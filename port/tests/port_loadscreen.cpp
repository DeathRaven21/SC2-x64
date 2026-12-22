#include "LoadingScreen.h"
#include "LoadingScreenLua.h"
#include "FrontendSession.h"
#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "sound_events.h"
#include "UISceneConsole.h"
#include "UISceneMovie.h"
#include "SessionExit.h"
#include "ScriptState.h"
#include "scenemovie_native.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "loadscreen_fixture.h"

namespace loadscreen {
using namespace Moho;
struct Audio : soundtest::Event {
    using soundtest::Event::GetParameter;
    soundtest::Parameter* GetParameter(int index) override {
        Check(index==0);
        return &params[0];
    }
    int ParameterCount() override { return 1; }
    void Stop(bool flag) override { std::printf(" stop%d",flag); }
};
struct Native {
    Audio sound;
    FrontendSession sessions;
    uiscene::Memory io;
    ScriptState vm;
    ui::SceneDisplay display;
    ui::SceneRuntime runtime{io,display};
    SessionPhase phase;
    SessionExit exit{phase};
    LoadingScreenHost host{runtime,exit,vm.Get()};
    LoadingScreen screen{host};
    ui::Element world;
    bool notice=false;
    scenemovie::Sample sample{trial};
    MauiMovieHost movieHost{nullptr,[this]{return std::make_unique<scenemovie::Player>(sample);}};
    std::unique_ptr<ui::SceneMovie> movie;
    Native() {
        (void)&uiscene::Generate;
        Check(!vm.Run(Script(),"@loading"));
        uiscene::Packed data;
        data.Space(152);
        Put(data.raw,0,1280);
        Put(data.raw,4,720);
        U count=Movie()?3:2;
        auto groups=data.Space(108*count);
        Put(data.raw,16,count);
        data.Link(20,groups);
        for (U j=0;j<count;++j) {
            U p=groups+j*108;
            data.Link(p+16,data.Space(28));
            data.String(p+20,j==0?"label_tip":j==1?"g_load_complete":"movie_bg");
            data.String(p+24,"");
            Put(data.raw,p+28,50+j);
            Put(data.raw,p+32,j==0);
            Put(data.raw,p+104,j);
        }
        io.data=data.Finish();
        host.profileChanged=&notice;
        host.controller=Controller();
        host.blocked=Blocked();
        host.worldFocus=&world;
        host.command=Command;
        host.evict=Evict;
        host.random=Random;
        host.pause=Pause;
        host.reloadKeys=Keys;
        host.sessions=&sessions;
        host.notice=Notice;
        host.play=[this](const char* name,SoundHandle& out) {
            Sound(name);
            if (HasMusic() && !std::strcmp(name,"fixture/music")) out.event=&sound;
        };
        host.transitions.show=[](ui::Scene&) { Transition(true); };
        host.transitions.hide=[](ui::Scene&) { Transition(false); };
        runtime.movie=[this](ui::Element& e) {
            movie=std::make_unique<ui::SceneMovie>(e,&movieHost);
            return movie.get();
        };
        runtime.disabled=true;
        runtime.inputChanged=Input;
    }
    void Eval(const std::string& script) { Check(!vm.Run(script,"@loading")); }
    void BindLoading() {
        LuaInitGroups groups;
        LoadingScreenLuaBindings loading(groups,screen);
        for (auto* group:{&groups.core,&groups.user}) {
            if (trial==2) for (auto* form=group->First();form;form=form->Next())
                std::printf(" %s %s %s",form->Name(),form->Category(),form->Help());
            group->Apply(vm.Get());
        }
    }
    void DirectComplete(bool immediate) {
        ScriptState sim;
        LuaInitGroups groups;
        LoadingTransitionBinding transition(groups);
        groups.core.Apply(sim.Get());
        Check(!sim.Run("assert(not UIGetTransitionToGame() and not UIShowLoadingScreen)","@simulation"));
        SetLoadingTransition(sim.Get(),screen.Transition());
        screen.Raise();
        screen.SetEnabled(immediate);
        screen.LoadComplete();
        Check(screen.Transition()->load()==immediate);
        Check(!sim.Run(immediate?"assert(UIGetTransitionToGame())":"assert(not UIGetTransitionToGame())","@simulation"));
        SetLoadingTransition(sim.Get(),{});
        Check(!sim.Run("assert(not UIGetTransitionToGame())","@simulation"));
    }
    void Initialize() {
        screen.Initialize(Path());
        Check(screen.panel && runtime.actions.Size()==2 && exit.GameCallback());
    }
    void Raise() { screen.Raise(); }
    void SelectPlayer() {
        screen.SetPlayer(Player());
        if (trial%11==2) return;
        GSMGameData game;
        game.mUnknown25=1;
        auto& p=game.mPlayers.emplace(0,GSMPlayerData{})->second;
        p.mUnknown10=trial%9==1?58:57;
        p.mUnknown2A=Human();
        p.mUnknown2B=Disconnected();
        sessions.connection=std::make_shared<GSMConnection>();
        sessions.Set(GameSessionManager::Create(game,p.mUnknown10));
        Check(sessions.connection->Attach(sessions.Stored()));
    }
    void Activate(bool value) { screen.Activate(value); }
    void SetEnabled(bool value) { screen.SetEnabled(value); }
    void SetReady(bool value) { screen.SetReady(value); }
    void Tick(float elapsed) { runtime.ticks.Update(elapsed); }
    void Exit(int reason) { exit.Request(reason,true); }
    void Press(bool keyboard,bool accept) {
        MauiEvent event;
        event.button=accept?EMJB_A:EMJB_B;
        Check(runtime.actions.Dispatch(world,event,keyboard?"PlayerReady":"LoadingScreenButtonHandler",""));
    }
    void Shutdown() { screen.Shutdown(); }
    void Show() {
        auto* scene=screen.panel;
        auto* complete=scene?scene->Find("g_load_complete"):nullptr;
        auto* tip=scene?scene->Find("label_tip"):nullptr;
        if (!scene) Check(!exit.GameCallback() && !runtime.actions.Size() && !runtime.disabled &&
                          runtime.stack.Entries().empty());
        Inspect(screen.interval,screen.remaining,screen.enabled,screen.ready,screen.pending,screen.completed,
                screen.Visible(),notice,scene!=nullptr,complete && complete->visible,
                tip && tip->visible,tip?tip->style.text:"");
    }
};
} // namespace loadscreen
int main(int argc,char** argv) { return loadscreen::Run<loadscreen::Native>(argc,argv); }

#include "MoviePlayback.h"
#include "UISceneConsole.h"
#include "MauiControl.h"
#include "ScriptState.h"
#include "scenemovie_native.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "movieplay_fixture.h"

namespace movieplay {
using namespace Moho;
struct Native {
    ScriptState vm;
    uiscene::Memory io;
    ui::SceneDisplay display;
    ui::SceneRuntime runtime{io,display};
    scenemovie::Sample sample{trial};
    MauiMovieHost media{nullptr,[this] { return std::make_unique<scenemovie::Player>(sample); }};
    std::unique_ptr<ui::SceneMovie> movie;
    MoviePlaybackHost host{runtime};
    MoviePlayback playback{host};
    ui::Element* label=nullptr;
    bool visible=true,dirty=false;
    Native() {
        (void)&uiscene::Generate;
        uiscene::Packed data;
        data.Space(152);
        Put(data.raw,0,1280);
        Put(data.raw,4,720);
        U group=data.Space(108);
        Put(data.raw,16,1); data.Link(20,group);
        U node=data.Space(120);
        Put(data.raw,80,1); data.Link(84,node);
        for (auto p:{group,node}) {
            auto rect=data.Space(28);
            data.Link(p+16,rect);
            Put(data.raw,rect+4,1280);
            Put(data.raw,rect+12,720);
            data.String(p+20,p==group?"l_subtitle":"movie");
            data.String(p+24,"");
            Put(data.raw,p+28,p==group?50:51);
            Put(data.raw,p+32,1);
        }
        data.String(node+108,"");
        Put(data.raw,node+112,scenemovie::Bits(1));
        io.data=data.Finish();
        runtime.movie=[this](ui::Element& control) {
            movie=std::make_unique<ui::SceneMovie>(control,&media);
            return movie.get();
        };
        host.controller=Controller();
        host.command=Command;
        host.blocked=Blocked;
        host.paused=InitialPause;
        host.pause=Pause;
        host.cursor=[&](bool value) { visible=value; dirty=true; };
        host.muteExcept=Muted;
        host.unmute=[] { Muted(""); };
        host.transitions.show=[](auto&) { movieplay::Visible(true); };
        host.transitions.hide=[](auto&) { movieplay::Visible(false); };
        playback.completed=Done;
    }
    void Initialize() {
        LuaInitGroups groups;
        MoviePlaybackLuaBindings bindings(groups,playback);
        for (auto* group:{&groups.core,&groups.user}) {
            if (!trial) for (auto* form=group->First();form;form=form->Next())
                std::printf(" %s %s %s",form->Name(),form->Category(),form->Help());
            group->Apply(vm.Get());
        }
        playback.Initialize();
        playback.Initialize();
        Check(playback.Initialized() && movie);
        label=playback.panel->Find("l_subtitle");
        Check(label && movie->label==label);
        Check(playback.Skippable());
    }
    void Eval(const std::string& script) { Check(!vm.Run(script,"@movie")); }
    void Set(bool value) { playback.SetFinished(value); }
    void Subtitles(bool value) { playback.Subtitles(value); }
    void Add(const char* path) { playback.Add(path); }
    void Tick() { playback.Update(); }
    void Press(U type,U key) {
        MauiEvent e;
        e.type=EMauiEventType(type);
        e.keyCode=int(key);
        Check(runtime.actions.Dispatch(movie->node,e,"SkipMovieHandler",""));
    }
    bool Visible() const { return playback.panel->visible; }
    void Stop() { movie->Stop(); }
    void Hide() { playback.Activate(false); }
    void Shutdown() {
        playback.Shutdown();
        movie.reset();
        Check(!playback.Initialized() && !runtime.actions.Size() && !playback.completed);
        // A controller can be released before its first tick on an empty list.
        if (!trial) {
            host.transitions.show={};
            host.transitions.hide={};
            playback.Initialize();
            playback.Activate(true);
            Check(!playback.Active() && runtime.actions.Size()==1);
            playback.Shutdown();
            movie.reset();
            Check(!runtime.actions.Size());
        }
    }
    void Show() {
        movieplay::Show(playback.Index(),unsigned(playback.Movies().size()),playback.Skippable(),
                        Visible(),playback.Active(),playback.Finished(),movie->playing,label->visible,
                        MAUI_SceneKeyboardFocus()==&playback.keyboard,visible,dirty,runtime.actions.Size());
    }
};
} // namespace movieplay
int main(int argc,char** argv) { return movieplay::Run<movieplay::Native>(argc,argv); }

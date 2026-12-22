#include "MoviePlayback.h"
#include "MauiCursor.h"
#include "UIManager.h"
#include "UISceneConsole.h"
#include "UISceneMovie.h"
#include "UserWorldInput.h"
#include "gpg/Str.h"

namespace Moho {

void MoviePlaybackHost::BindInput(UserWorldInput& input) {
    paused=[&input] { return input.pad.BlocksCancel(); };
    blocked=[&input] { return input.pause.blocked; };
    pause=[&input](bool value) { if (value) input.Pause(); else input.Resume(); };
}

MoviePlayback::MoviePlayback(MoviePlaybackHost& services):host(services) {
    keyboard.handle=[this](const MauiEvent& event) { return Handle(event); };
}
MoviePlayback::~MoviePlayback() {
    if (panel) Shutdown();
}

void MoviePlayback::Initialize() {
    if (panel) return;
    auto& runtime=host.runtime;
    panel=runtime.stack.Load("movieplayback","movie");
    if (!panel) return;
    host.transitions.SetVisible(*panel,false);
    index=0;
    auto* label=panel->Find("l_subtitle");
    if (auto* control=panel->Find("movie")) {
        movie=runtime.movie?runtime.movie(*control):nullptr;
        // A scene without a decoder still consumes its list of requests.
        if (!movie) {
            owned=std::make_unique<ui::SceneMovie>(*control,nullptr);
            movie=owned.get();
        }
        movie->label=label;                                                    // 0xc89220
    }
}

void MoviePlayback::Shutdown() {
    if (!panel) return;
    if (host.runtime.ticks.focus && movie && host.runtime.ticks.focus==&movie->node)
        host.runtime.ticks.SetFocus(nullptr);
    if (bound) host.runtime.actions.Unbind("SkipMovieHandler");
    bound=active=false;
    keyboard.AbandonKeyboardFocus();
    owned.reset();
    movie=nullptr;
    host.runtime.stack.Remove("movieplayback");
    panel=nullptr;
    movies.clear();
    index=0;
    completed={};
}

void MoviePlayback::Activate(bool value) {
    if (!panel) return;
    auto& runtime=host.runtime;
    auto cursor=[this](bool visible) {
        if (host.cursor) host.cursor(visible);
        else if (auto* ui=CUIManager::Current()) {
            if (auto* p=ui->Cursor()) {
                if (visible) p->Show();
                else p->Hide();
            }
        }
    };
    if (value) {
        SetFinished(false);
        runtime.actions.Bind("SkipMovieHandler",[this](auto&,const MauiEvent& event,auto&) {
            return Handle(event);
        });
        bound=true;
        if (index<movies.size() && movie) {
            if (host.pause && (!host.blocked || !host.blocked())) host.pause(true);
            if (host.controller) runtime.ticks.SetFocus(&movie->node);
            cursor(false);
            keyboard.AcquireKeyboardFocus(false);
            if (host.muteExcept) host.muteExcept("VO");
            if (host.command) host.command("ren_Oblivion true");
            active=true;
        }
    } else {
        runtime.actions.Unbind("SkipMovieHandler");
        bound=false;
        if (host.pause && (!host.blocked || !host.blocked())) host.pause(false);
        if (host.controller) runtime.ticks.SetFocus(nullptr);
        cursor(true);
        if (movie) {
            if (movie->playing) movie->Stop();
            keyboard.AbandonKeyboardFocus();
        }
        if (host.unmute) host.unmute();
        if (host.command) host.command("ren_Oblivion false");
        active=false;
        index=0;
        movies.clear();
    }
    host.transitions.SetVisible(*panel,value);
}

void MoviePlayback::Update() {
    if (!panel || !panel->visible) return;
    if (host.pause && (!host.paused || !host.paused()) && (!host.blocked || !host.blocked()))
        host.pause(true);
    if (!movie || movie->playing) return;
    if (index<movies.size()) {
        movie->Stop();
        movie->Open(movies[index].c_str(),true,true);
        movie->Play();
        ++index;
        return;
    }
    Activate(false);
    SetFinished(true);
    auto done=completed;
    if (done) done();
}

void MoviePlayback::Add(const char* path) {
    movies.emplace_back(path);
}

void MoviePlayback::Skip() {
    if (movie && movie->player) movie->Stop();
    SetFinished(true);
}

void MoviePlayback::Subtitles(bool value) {
    if (panel) if (auto* control=panel->Find("l_subtitle")) control->SetVisible(value);
}

bool MoviePlayback::Handle(const MauiEvent& event) {
    if ((event.type!=MET_Char || event.keyCode==27) && skippable) Skip();
    return true;
}

void MoviePlayback::Play(const char* names,bool allowSkip) {
    std::vector<std::string> paths;
    gpg::STR_GetTokens(names,",",&paths);
    for (const auto& path:paths) Add(path.c_str());
    SetSkippable(allowSkip);
    Activate(true);
}
} // namespace Moho

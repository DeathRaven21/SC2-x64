#pragma once
#include "LuaBinder.h"
#include "MauiFrameInput.h"
#include "UISceneTransitions.h"
#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace Moho {
namespace ui { class SceneRuntime; class SceneMovie; }
class UserWorldInput;

// The frontend and the in-game HUD each supply a scene runtime. The
// scene runtime retains movie controls until the playback panel closes.
struct MoviePlaybackHost {
    explicit MoviePlaybackHost(ui::SceneRuntime& ui):runtime(ui) {}
    ui::SceneRuntime& runtime;
    ui::SceneTransitions transitions;
    bool controller=false;
    std::function<void(const char*)> command;
    std::function<void(bool)> cursor;
    std::function<void(const char*)> muteExcept;
    std::function<void()> unmute;
    std::function<bool()> paused,blocked;
    std::function<void(bool)> pause;
    void BindInput(UserWorldInput&);
};

using MovieFinished=std::shared_ptr<std::atomic<bool>>;
class MoviePlayback {
public:
    explicit MoviePlayback(MoviePlaybackHost&);                               // 0xc89230
    ~MoviePlayback();                                                         // 0xc892b0
    MoviePlayback(const MoviePlayback&)=delete;
    MoviePlayback& operator=(const MoviePlayback&)=delete;
    void Initialize();                                                        // 0xc89300
    void Shutdown();                                                          // 0xc89400
    void Activate(bool);                                                      // 0xc89450
    void Update();                                                            // 0xc89670
    void Add(const char*);                                                     // 0xc89770
    void Skip();                                                              // 0xc89810
    void Subtitles(bool);                                                     // 0xc89850
    bool Handle(const MauiEvent&);                                            // 0xc89880
    void Play(const char*,bool);

    void SetSkippable(bool value) { skippable=value; }                        // 0xc891d0
    bool Skippable() const { return skippable; }                               // 0xc891e0
    bool Initialized() const { return panel!=nullptr; }                        // 0xc891f0
    void SetFinished(bool value) { finished->store(value); }                  // 0xc89200
    bool Finished() const { return finished->load(); }                        // 0xc89210
    MovieFinished Signal() const { return finished; }
    bool Active() const { return active; }
    unsigned Index() const { return index; }
    const std::vector<std::string>& Movies() const { return movies; }

    ui::Scene* panel=nullptr;
    std::function<void()> completed;
    MauiSceneTarget keyboard;
private:
    MoviePlaybackHost& host;
    std::vector<std::string> movies;
    unsigned index=0;
    bool skippable=true,active=false,bound=false;
    MovieFinished finished=std::make_shared<std::atomic<bool>>(false);
    std::unique_ptr<ui::SceneMovie> owned;
    ui::SceneMovie* movie=nullptr;
};

class MovieFinishedBinding final : public CScrLuaBinder {
public:
    explicit MovieFinishedBinding(LuaInitGroups&,MovieFinished={});
    void Apply(lua_State*) const override;
private:
    MovieFinished mSignal;
};
void SetMovieFinishedSignal(lua_State*,MovieFinished);
class MoviePlaybackLuaBindings {
public:
    MoviePlaybackLuaBindings(LuaInitGroups&,MoviePlayback&);
private:
    CScrLuaBinder mPlay,mSubtitles;
    MovieFinishedBinding mCheck;
};
} // namespace Moho

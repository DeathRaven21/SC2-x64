#pragma once
#include "AudioEvent.h"
#include "UISceneTransitions.h"
#include <functional>
#include <atomic>
#include <memory>

struct lua_State;
struct GSMGameData;
namespace Moho {
class FrontendSession;
class SessionExit;
namespace ui { class SceneRuntime; }

struct LoadingScreenHost {
    LoadingScreenHost(ui::SceneRuntime& ui,SessionExit& session,lua_State* lua)
        : runtime(ui),exit(session),state(lua) {}
    ui::SceneRuntime& runtime;
    SessionExit& exit;
    lua_State* state;
    FrontendSession* sessions=nullptr;
    ui::SceneTransitions transitions;
    ui::Element* worldFocus=nullptr;
    bool controller=false,blocked=false;
    bool* profileChanged=nullptr;                                                 // 0x18f60e0
    std::function<void(const char*)> command,evict,notice;
    std::function<void(bool)> pause,reloadKeys;
    std::function<void(const char*,SoundHandle&)> play;
    std::function<unsigned(unsigned,unsigned)> random;
};

class LoadingScreen {
public:
    explicit LoadingScreen(LoadingScreenHost& h) : host(h) {}                 // 0xbeaa20
    ~LoadingScreen();                                                          // 0xbeaab0
    LoadingScreen(const LoadingScreen&)=delete;
    LoadingScreen& operator=(const LoadingScreen&)=delete;

    void Initialize(const std::string& movie);                                 // 0xbeab00
    void Activate(bool);                                                       // 0xbeb120
    bool Visible() const { return visible; }                                   // 0xc49e80
    void Shutdown();                                                          // 0xbeae20
    void UpdateTip(float);                                                     // 0xbeaed0
    void SetReady(bool);                                                       // 0xbeb550
    void SetEnabled(bool);                                                     // 0xbeb530
    void SetPlayer(unsigned id) { player=id; }                                 // 0xbeb700
    void Raise();                                                              // 0xbeb610
    void Show(const std::string& movie);                                       // 0xbeb780
    void LoadComplete();                                                       // 0xbeb8f0
    std::shared_ptr<const std::atomic<bool>> Transition() const { return transition; }
    void Continue();                                                           // 0xbeb350

    ui::Scene* panel=nullptr;
    SoundHandle sound;
    float interval=0,remaining=0;
    bool enabled=true,ready=false,pending=false,completed=false;
private:
    LoadingScreenHost& host;
    unsigned player=~0u;
    bool visible=false;
    void ShowReady();                                                          // 0xbeb4b0
    void Play(const char*,SoundHandle&);
    static void Exit(int);                                                     // 0xbeaa00
    static void GameChanged(const GSMGameData&) {}                            // 0xbeaa10
    static void Tick(float);                                                   // 0xbeaea0
    static thread_local LoadingScreen* current;
    std::shared_ptr<std::atomic<bool>> transition=std::make_shared<std::atomic<bool>>(false);
};
} // namespace Moho

#pragma once
#include "UIDialog.h"
#include <functional>
#include <string>

struct lua_State;
namespace Moho {
class CUserPrefs;
class CMauiCursor;
class LoadingScreen;
class SessionExit;
class UIFrontEnd;
struct SoundHandle;
namespace ui { class SceneRuntime; }

// Menus are owned by the shell. Each keeps its own UI state and action
// registrations while these bindings order the individual transitions.
struct FrontendPanel {
    std::function<void()> initialize,shutdown;
    std::function<void(bool)> activate;

    template<class Menu> void Bind(Menu& menu) {
        initialize=[&menu] { menu.Initialize(); };
        shutdown=[&menu] { menu.Shutdown(); };
    }
    template<class Menu> void BindWindow(Menu& menu) {
        Bind(menu);
        activate=[&menu](bool value) { menu.Activate(value); };
    }
    void Initialize() const { if (initialize) initialize(); }
    void Shutdown() const { if (shutdown) shutdown(); }
    void Activate(bool value) const { if (activate) activate(value); }
};

struct FrontendHost {
    FrontendHost(ui::SceneRuntime& ui,SessionExit& session,CUserPrefs& prefs,lua_State* lua)
        : runtime(ui),exit(session),preferences(prefs),state(lua) {}
    ui::SceneRuntime& runtime;
    SessionExit& exit;
    CUserPrefs& preferences;
    lua_State* state;
    LoadingScreen* loading=nullptr;
    ui::Element* defaultFocus=nullptr;
    bool controller=false,dlcAvailable=false;
    std::function<CMauiCursor*()> cursor;
    bool* leaderboardInitialized=nullptr;
    bool* skirmishChanged=nullptr;
    bool* mainActive=nullptr;

    FrontendPanel main,live,browser,options,movies,hostGame,saves,replays,ranked,skirmish;
    FrontendPanel playerOptions,exclusions,customAI,campaign,leaderboards,dialog,searchOptions;
    FrontendPanel matchmaking;
    std::function<void()> closeSkirmish,loadOptions,moveLegacy,refreshMaps;
    std::function<void(const std::string&)> markChanged;
    std::function<void(bool,bool)> saveOptions;
    std::function<void(bool)> deviceLoad;
    std::function<void(ui::Element&)> refresh;
    std::function<std::string(const char*,const char*)> localize;
    std::function<void(const DialogRequest&)> showDialog;
    std::function<void(const char*)> reverb;
    std::function<void(const char*,SoundHandle&)> play;

    bool lightsEnabled=false;
    unsigned currentColor=0,targetColor=0;
    std::function<void(unsigned,unsigned)> color;
    std::function<void()> commit;

    template<class Menu> void BindMain(Menu& menu) {
        main.BindWindow(menu);
        mainActive=&menu.active;
    }
    template<class Menu> void BindOptions(Menu& menu) {
        options.BindWindow(menu);
        loadOptions=[&menu] { menu.LoadValues(); };
        markChanged=[&menu](const std::string& key) { menu.MarkChanged(key); };
        saveOptions=[&menu](bool force,bool apply) { menu.SaveValues(force,apply); };
    }
    template<class Menu> void BindSkirmish(Menu& menu) {
        skirmish.Bind(menu);
        closeSkirmish=[&menu] { menu.Close(); };
        skirmishChanged=&menu.changed;
    }
    void BindDialog(UIDialog& menu) {
        dialog.Bind(menu);
        showDialog=[&menu](const DialogRequest& request) { menu.Show(request); };
    }
};

class FrontendLifecycle {
public:
    FrontendLifecycle(UIFrontEnd& menu,FrontendHost& services) : front(menu),host(services) {}
    ~FrontendLifecycle();
    FrontendLifecycle(const FrontendLifecycle&)=delete;
    FrontendLifecycle& operator=(const FrontendLifecycle&)=delete;

    void Initialize();                                                        // 0xc49ff0
    void Shutdown();                                                          // 0xc4ab40
    bool MainActive() const { return host.mainActive && *host.mainActive; }     // 0xc49e60
    void OnExit(int reason);                                                  // 0xc4a900
private:
    UIFrontEnd& front;
    FrontendHost& host;
    static thread_local FrontendLifecycle* current;
    static void Exit(int);
    void Warn(const char*);
    void LoadSettings();
    void Reverb(const char*);
    void Remove(const FrontendPanel&,const char*,const char* analog=nullptr,const char* button=nullptr);
};
} // namespace Moho

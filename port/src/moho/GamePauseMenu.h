#pragma once
#include "LuaBinder.h"
#include "UIDialog.h"
#include "UISceneBindings.h"
#include <memory>

class GameSessionManager;
namespace Moho {
class CSimDriver;
class SessionExit;
class UserWorldInput;
struct SessionPhase;
namespace ui {
class SceneStack;
class SceneRuntime;

struct GamePauseHost {
    explicit GamePauseHost(SceneActions&,SceneStack* stack=nullptr);
    explicit GamePauseHost(SceneRuntime&);
    SceneActions& actions;
    SceneTransitions transitions;
    Scene* options=nullptr;
    Element* worldFocus=nullptr;
    SessionPhase* phase=nullptr;
    SessionExit* exit=nullptr;
    bool controller=false,hasSession=false,hidden=false;
    bool multiplayer=false,replay=false,scoreboard=false,hasArmy=false;
    std::string scenarioName;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<void(Element&)> refresh;
    std::function<void(Element*)> focus;
    std::function<void(bool)> gestures,worldInput;
    std::function<void()> pause,resume,hideScoreboard,openOptions;
    std::function<void(bool load,bool campaign)> files;
    std::function<GameSessionManager*()> current;
    std::function<std::string(const char*,const char*)> localize;
    std::function<void(const DialogRequest&)> dialog;
    std::function<void()> stopRecording,quit,eject,summary;
    // Hosts without the frontend manager and phase can consume the same
    // confirmed requests through their local session switcher.
    bool campaign=false;
    std::function<void()> confirmedExit,confirmedRestart;
    void BindPlayer(UserWorldInput&,CSimDriver&);
};

// An attached scene remains owned by its caller. Initialize loads the
// original alias from the active stack instead. The host outlives the menu.
class GamePauseMenu {
public:
    explicit GamePauseMenu(GamePauseHost& context):host(context) {}             // 0xbe1af0
    ~GamePauseMenu();
    GamePauseMenu(const GamePauseMenu&)=delete;
    GamePauseMenu& operator=(const GamePauseMenu&)=delete;
    bool Initialize();                                                         // 0xbe1b20
    void Attach(Scene&);
    void Shutdown();                                                           // 0xbe1c80
    void Show(bool);                                                            // 0xbe1d00
    void Toggle();                                                              // 0xbe2ef0
    bool Requested() const { return requested; }
    Scene* Panel() const { return panel; }
private:
    enum Action : unsigned { Button,Save,End,Resume,Load,Restart,Options,Tip };
    struct Pending { GamePauseMenu* menu; };
    GamePauseHost& host;
    Scene* panel=nullptr;
    bool requested=false,ready=false,owned=false;
    unsigned bindings=0;
    std::shared_ptr<Pending> pending;
    void Bind(Scene&,bool);
    bool Dispatch(Action,const MauiEvent&);
    void Disable(const char*);
    void Confirm(bool restart);
    void EndGame();                                                             // 0xbe1fd0
    void RestartGame();                                                         // 0xbe2080
};

struct GamePauseBinding {
    explicit GamePauseBinding(LuaInitGroups&,GamePauseMenu* target=nullptr);
    GamePauseMenu* menu;
private:
    CScrLuaBinder toggle;
};
} // namespace ui
} // namespace Moho

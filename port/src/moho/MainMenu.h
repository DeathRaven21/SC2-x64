#pragma once
#include "UISceneTransitions.h"
#include <mutex>

class GameSessionManager;
struct GSMGameData;
struct lua_State;
namespace Moho {
struct FrontendSessionArgs;
class SkirmishSetup;
class LiveMenu;
enum class MainMenuAction {
    Tooltip,Continue,Tutorial,Campaign,Skirmish,QuickMatch,Avatar,Chat,Leaderboards,
    Ranked,ToggleDLC,PublicGame,PrivateGame,LanGame,Live,Extras,Options,Exit,
    Credits,Replays,Host,LoadCampaign,LoadSkirmish,ShowGroup,Button
};

struct MainMenuDialog {
    std::string message,accept,cancel;
    std::function<void()> confirm;
};

// The enclosing frontend owns all scenes, focus targets and shared flags.
// Service subscriptions are paired in the order the original menu uses.
struct MainMenuHost {
    bool controller=false,dlcAvailable=false;
    bool* dlcEnabled=nullptr;                                                  // 0x18f60e3
    bool* navigation=nullptr;                                                  // 0x18f253c
    ui::Element* defaultFocus=nullptr;                                         // 0x18f6020
    ui::SceneTransitions transitions;
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,unbind;
    std::function<void(const char*,MainMenuAction)> bind;
    std::function<void(ui::Element&,int)> configureWheel;
    std::function<void(ui::Element*)> focus;
    std::function<std::string(const char*,const char*)> localize;
    std::function<void()> closeSession,refreshUser;
    std::function<void(bool)> frameUpdates,userUpdates,joinRequests,joinResults,acceptRequests;
    std::function<std::string()> displayName;
    std::function<void(const std::string&)> selectUser;

    std::function<void()> resume,tutorial,exit,requestPause;
    const bool* pauseBlocked=nullptr;                                          // user world +0x4be
    std::function<void(bool)> campaign,options,setDLC;
    std::function<void(int,bool,bool)> savedGames;
    std::function<void(int,bool)> replays,skirmish;
    std::function<void(const MainMenuDialog&)> dialog;
    bool allowMultiplayer=true;                                                // 0x18f2340
    bool catalogReady=false;
    std::function<void()> activateMods;
    std::function<void(bool,bool)> loadSetup;
    std::function<bool(const FrontendSessionArgs&,int)> openSession;

    lua_State* lua=nullptr;
    std::function<void(bool)> pauseBackdrop,showCredits;
    std::function<void(const char*)> creditsMovie;
    std::function<void(std::function<void()>)> creditsFinished;

    std::function<void(bool)> ranked,hostGame;
    std::function<void(int,bool)> browseGames,requestExit;
    std::function<void(int)> setMode;
    std::function<void(const char*)> overlay;
    std::function<void()> chat,leaderboards,closeDialog,cancelQuickMatch,capturePrimary;
    std::function<bool()> dialogVisible,hasAvatar,primaryCaptured;
    std::function<void(ui::Element&)> applyAvatar;
    std::function<unsigned()> ticks;
    const SkirmishSetup* catalog=nullptr;
    std::function<std::string()> lastScenario;
    std::function<void(const GSMGameData&)> quickMatch;
    GameSessionManager** session=nullptr;
    std::function<bool(const GameSessionManager*)> currentSession;
    bool* skirmishRefreshMap=nullptr;
    bool* skirmishRefreshSlots=nullptr;

    // Optional override for hosts which provide their own service actions.
    std::function<bool(MainMenuAction,const MauiEvent&,ui::Element*,const std::string&)> external;
};

class MainMenu {
public:
    explicit MainMenu(MainMenuHost& host) : host(host) {}                     // 0xc58b50
    ~MainMenu()=default;                                                       // 0xc58bb0
    void Initialize();                                                         // 0xc58bf0
    void Shutdown();                                                           // 0xc59010
    void Activate(bool);                                                       // 0xc59130
    void Update();                                                             // 0xc592e0
    void JoinStarted();                                                        // 0xc59470
    void JoinResult(bool success,unsigned error,GameSessionManager*);          // 0xc59560
    bool QuickMatchResult(GameSessionManager*,int status);                     // 0xc59830
    void RefreshUser();                                                        // 0xc59960
    bool Dispatch(MainMenuAction,const MauiEvent&,ui::Element*,const std::string&);
    void RequestCampaign();                                                   // 0xc59d30
    void RequestSkirmish();                                                    // 0xc59dd0
    void RequestLive(LiveMenu&);                                              // 0xc5a3f0
    bool ForceExitToWindows() const;                                          // 0xc5a950
    void RequestCredits();                                                     // 0xc5ad00
    void EndCredits();                                                         // 0xc5af80

    ui::Scene* menu=nullptr;
    bool active=false;
private:
    std::string Localized(const char* table,const char* key) const;
    void ExitDialog(bool controller);
    void ShowGroup(const std::string&);
    void CloseDialog();
    void Connecting(bool quick);
    void JoinError(unsigned);
    void CompleteJoin(GameSessionManager*);                                   // 0xc598f0
    void RequestQuickMatch();                                                  // 0xc5a090
    bool Multiplayer(MainMenuAction,const MauiEvent&);
    MainMenuHost& host;
    bool creditsPending=false;
    std::recursive_mutex joinMutex;
    enum class Pending { None,Joined,Failed } pending=Pending::None;
    GameSessionManager* pendingSession=nullptr; // borrowed until the next frame
};
} // namespace Moho

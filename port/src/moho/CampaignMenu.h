#pragma once
#include "CampaignState.h"
#include "MauiEvent.h"
#include "UISceneTransitions.h"
#include <functional>

class GameSessionManager;
struct GSMGameData;
struct GSMPlayerData;
namespace Moho {
namespace ui { class SceneMovie; }
enum class CampaignAction {
    JoystickButton,JoystickAnalog,SelectButton,SelectFaction,Tooltip,ToMainMenu,
    Start,Next,Previous,Progress,Difficulty,Load,SkipNIS
};

// The frontend owns the session and persistent preferences. All records
// passed to its update functions are borrowed for that call only.
struct CampaignLaunch {
    bool* frontend=nullptr;                                                     // 0x18f60b0
    std::function<void(const char*,const LuaObject&)> storePreference;
    std::function<void()> updateProfile,flushPreferences;
    std::function<GameSessionManager*(const char*,const char*)> openSession;
    std::function<unsigned()> elapsedTicks;
    std::function<void(GameSessionManager&,const GSMGameData&,unsigned)> submitGame;
    std::function<void(GameSessionManager&,const GSMPlayerData&,unsigned)> submitPlayer;
    std::function<bool(GameSessionManager&,bool)> start;
};

struct CampaignHost {
    lua_State* lua=nullptr;
    bool controller=false;
    ui::SceneTransitions transitions;
    // Arguments are the scene alias and packaged definition name. The scene
    // manager retains ownership through the corresponding removal call.
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<void(const char*,CampaignAction)> bind;
    std::function<void(const char*)> unbind;
    std::function<void(ui::Element&,int)> configureWheel;
    std::function<void(ui::Element*)> focus;
    std::function<void(ui::Element&)> check;
    std::function<std::string(const char*,const char*)> tooltip;
    std::function<void(const char*)> evict,backSound,play;
    std::function<void(bool)> mainMenu;
    std::function<void(int,bool,bool)> savedGames;
    ui::Scene* backdrop=nullptr;                                               // 0x18f60dc
    ui::SceneMovie* preview=nullptr;
    ui::Element* defaultFocus=nullptr;
    bool* navigation=nullptr;                                                  // 0x18f253c

    bool* navigationChanged=nullptr;                                          // 0x18f253d
    std::function<void(CBackgroundTask&)> startPreload;
    std::function<void()> resetFrontend;
    CampaignLaunch game;
    GameSessionManager* session=nullptr;
    std::function<bool(const GameSessionManager*)> currentSession;
    std::function<void(GameSessionManager&,bool)> closeSession;

    std::function<LuaObject(const char*)> preference;
    std::function<int(const char*,int)> preferenceInt;
    std::function<void(ui::Element&)> prepare,refresh;

    // Campaign actions can also be supplied by a detached frontend.
    std::function<void()> launch,refreshDifficulty;
    std::function<void(bool)> activate;
    std::function<void(int)> selectOperation;
    std::function<void(const std::string&)> selectFaction;
};

class CampaignMenu : public CampaignState {
public:
    CampaignMenu(const CommandLine& args,CampaignHost& host) : CampaignState(args),host(host) {}
    void Initialize();                                                         // 0xc2b9b0
    void Shutdown();                                                           // 0xc2be90
    bool Dispatch(CampaignAction,const MauiEvent&,ui::Element* source,
                  const std::string& argument);                               // 0xc31150..0xc31cb0
    void StartWithSound();                                                    // 0xc31050
    void Activate(bool active);                                               // 0xc2bf40
    void SelectFaction(const std::string& name);                              // 0xc2c710
    bool Launch();                                                              // 0xc2db20
    bool StartTutorial();                                                      // 0xc2e200
    void SelectOperation(int requested);                                      // 0xc2cbc0
    void RefreshFactions();                                                   // 0xc2e2c0
    void RefreshProgress();                                                   // 0xc2ec00
    void SetProgress(bool selected);                                          // 0xc2d900, 0xc2da10
    void ShowDifficulty();                                                     // 0xc30d10
    void RefreshMedals();                                                      // 0xc2d370
private:
    static std::string Text(const LuaObject&);
    LuaObject CurrentProfile() const;
    LuaObject ProfileAt(const LuaObject&) const;
    void RememberMission();
    void RequestLaunch();
    void Play(const char* key);
    void Check(ui::Element*,bool force=false);
    void Enable(ui::Element*,bool enabled);
    void Marker(ui::Element*,bool selected);
    void EvictMovies();
    void ToMainMenu();
    void Step(int direction);
    void UpdateDifficulty();
    void ToggleDifficulty();
    bool CurrentSession() const;
    CampaignHost& host;
};
} // namespace Moho

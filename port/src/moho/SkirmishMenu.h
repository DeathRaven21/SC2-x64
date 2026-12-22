#pragma once
#include "BackgroundTask.h"
#include "CustomAINames.h"
#include "FrontendMenuHost.h"
#include "FrontendSessionArgs.h"
#include "GameSessionManager.h"
#include "LuaObject.h"
#include "SkirmishSetup.h"
#include "UIListBox.h"

namespace Moho {
enum class SkirmishAction {
    Analog,Button,CancelDropdown,Launch,AIToggle,AISelect,TeamToggle,TeamSelect,
    ColorToggle,ColorSelect,FactionToggle,FactionSelect,MapSelect,CheckSubmitChat,
    Back,ShowExclusions,GameTypeOptions,ShowGameOption,GameOptionSelect,SelectFlag,
    MuteToggle,ToggleVoice,TestPing,SetPlayerReady,ObserveButton,SelectAvatar,
    GameTypeAnalog,GameTypeButton,MapSelectButton,MapSelectAnalog
};
struct SkirmishMenuHost : FrontendMenuHost<SkirmishAction> {
    lua_State* lua=nullptr;
    std::function<void(const char*)> preload;
    std::function<int(const char*,int)> preferenceInt;
    std::function<std::string(const char*,const char*)> preferenceText;
    const SkirmishSetup* catalog=nullptr;
    std::function<LuaObject(const char*)> preference;
    std::function<void(const char*,const LuaObject&)> storePreference;
    ui::Scene* backdrop=nullptr;
    bool* navigationChanged=nullptr;
    bool* transitioning=nullptr;                                               // 0x18f60b0
    bool* dlcEnabled=nullptr;
    GameSessionManager* session=nullptr;
    std::function<bool(const GameSessionManager*)> currentSession;
    std::function<void(bool)> resize,sessionEvents,actions,speaking;
    std::function<void(ui::Element&)> scrollBottom;
    std::function<void(bool,const char*)> sendChat;
    std::function<void()> gameEnded;
    std::function<void()> cancelSession,syncMap;
    std::function<void(bool)> launchSession;
    std::function<float(unsigned)> ping;
    std::function<bool(unsigned)> hasVoice,muted;
    std::function<void(const char*)> prepare;
    std::function<std::string()> lastScenario;
    std::function<void(bool,bool)> loadSetup;
    std::function<void()> applyMap,displayMap,fillMapList,refreshPlayers,selectHost;
    std::function<void(int)> selectSeat;
    std::function<void(GSMGameData&,bool)> applyOptions;
    std::function<void(const GSMGameData&)> displayOptions;
    std::function<void(const GSMPlayerData&)> submitPlayer;
    std::function<bool(bool)> loadPacks;
    std::function<bool()> dialogVisible,selectorVisible,exclusionsVisible;
    std::function<void(bool)> toggleDialog;
    std::function<void()> closeSelector,closeExclusions;
    std::function<void(const std::string&,const std::string&)> warning;
};

// This controller retains the unfiltered Lua options and the editable
// selection for each option. The launcher's map catalog is read-only.
class SkirmishMenu {
public:
    struct Option {                                                            // 0xc6d720
        int selected=0,initial=0,index=0;
        std::string label,help,key,pref,controllerOverride;
        std::vector<SkirmishSetup::Choice> values;
    };
    using Levels=std::map<int,float>;
    explicit SkirmishMenu(SkirmishMenuHost& owner);                            // 0xc6d930
    SkirmishMenu(const SkirmishMenu&)=delete;
    SkirmishMenu& operator=(const SkirmishMenu&)=delete;
    ~SkirmishMenu();                                                           // 0xc6db60
    void Initialize();                                                         // 0xc6dcc0
    void Shutdown();                                                           // 0xc6f1e0
    bool PreloadMovies();                                                      // 0xc6dc70
    void LoadOptions();                                                        // 0xc6dd80
    Levels CopyLevels() const { return levels; }                              // 0xc6d810
    void Close();                                                             // 0xc6f230
    void Open(int mode,int extra);                                            // 0xc6f290
    void Activate(bool,int mode,int extra,const FrontendSessionArgs&);         // 0xc6f300
    void SessionEvents(bool);                                                 // 0xc700e0,0xc70270
    void Actions(bool);                                                       // 0xc70400,0xc705a0
    void Update(float elapsed);                                               // 0xc706f0
    void UpdateStatus(float elapsed);                                         // 0xc70ae0
    void ShowSpeaker(const GSMPlayerData&);                                   // 0xc70fa0
    void Speaking(unsigned player);                                           // 0xc71180
    void ShowExclusionsMark();                                                // 0xc77370
    void Leave();                                                             // 0xc7de70
    void Disconnected(const std::string&);                                    // 0xc7c240
    void SubmitChat(const std::string&);                                      // 0xc7c3b0
    void AppendChat(const std::string&);                                      // 0xc7c560

    SkirmishMenuHost& host;
    std::shared_ptr<CBackgroundTask> preload;
    ui::Scene* menu=nullptr;
    LuaObject globalOptions;
    std::vector<Option> options;
    ui::Element* contextY=nullptr;
    UICustomAI::PlayerNames names;
    std::map<int,bool> slots;
    Levels levels;
    bool loaded=false,initialized=false,active=false;
    std::string name;
    int mode=0,extra=0;
    unsigned voiceState=0;
    ui::ListBox playerList;
    const SkirmishSetup::Map* map=nullptr;
    bool multiplayer=false,voice=false,changed=false,refreshMap=false,refreshSlots=false;
    bool launchPending=false,connectionLost=false,kicked=false;
    float voiceElapsed=0,pingElapsed=0;
    unsigned localIndex=0;
private:
    struct Listeners {
        std::recursive_mutex lock;
        SkirmishMenu* owner=nullptr;
    };
    std::shared_ptr<Listeners> listeners;
    void Signal(const GameSessionManager::Event&);
    void ReturnToMenu(bool* pending);
    void Microphone(const GSMPlayerData&,bool speaking);
    bool Current() const;
    bool DLC() const;
    void SaveOptions();
    void MouseControls();
    void ControllerControls();
    void VoiceButton();
    void Visible(const char*,bool);
};
} // namespace Moho

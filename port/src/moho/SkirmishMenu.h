#pragma once
#include "BackgroundTask.h"
#include "CustomAINames.h"
#include "CustomAIPlayer.h"
#include "FrontendMenuHost.h"
#include "FrontendSessionArgs.h"
#include "GameSessionManager.h"
#include "LuaObject.h"
#include "SkirmishSetup.h"
#include "UIListBox.h"

namespace Moho {
struct DialogRequest;
class GSMConnection;
class SkirmishPlayerMenu;
namespace ui { struct SceneRadio; }
namespace UICustomAI { struct Menu; }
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
    SkirmishAITypes AITypes() const { return {lua,catalog}; }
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
    std::function<void()> requestTrim,syncMap;
    std::function<void()> requestLaunch,openExclusions;
    std::function<void(const DialogRequest&)> dialog;
    std::function<void(ui::Element&)> clearEdit;
    std::function<bool(bool)> launchSession;
    std::function<void(const std::shared_ptr<CBackgroundTask>&)> startPreload;
    std::function<float(unsigned)> ping;
    std::function<bool(unsigned)> hasVoice,muted;
    std::function<void(const char*)> prepare;
    std::function<std::string()> lastScenario;
    std::function<void(bool,bool)> loadSetup;
    std::function<bool(int)> hasMapPack;
    ID3DDeviceResources* device=nullptr;
    ui::SceneTextures* textures=nullptr;
    std::function<void()> applyMap,displayMap,fillMapList,refreshPlayers,selectHost;
    std::function<void(int)> selectSeat;
    std::function<void(GSMGameData&,bool)> applyOptions;
    std::function<void(const GSMGameData&)> displayOptions;
    std::function<void(const GSMGameData&,unsigned)> submitGame;
    std::function<void(const GSMPlayerData&)> submitPlayer;
    std::function<void(unsigned,bool)> setMuted;
    std::function<void(bool)> recording;
    std::function<void()> testPing,observe;
    std::function<void(unsigned)> showStarts;
    std::function<void(long long)> showProfile;
    UICustomAI::RandomIndex random;
    UICustomAI::ScriptReader reader;
    SkirmishPlayerMenu* playerOptions=nullptr;
    UICustomAI::Menu* customAI=nullptr;
    std::function<void(const char*)> selectionSound;
    std::function<bool(bool)> loadPacks;
    std::function<bool()> dialogVisible,selectorVisible,exclusionsVisible;
    std::function<void(bool)> toggleDialog;
    std::function<void()> closeSelector,closeExclusions;
    std::function<void(const std::string&,const std::string&)> warning;
    int viewWidth=0,viewHeight=0;
    std::function<float(const ui::Element&,const char*)> measureText;
    ui::SceneRadio* readyToggle=nullptr;
    std::function<bool(ui::Element&,long long)> applyAvatar;
    void SetConnection(const std::shared_ptr<GSMConnection>&);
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
    void ApplyMap();                                                          // 0xc71280
    void RefreshMapPreview();                                                 // 0xc713b0
    void Resize();                                                            // 0xc713d0
    void ShowStarts(unsigned selected);                                       // 0xc71400
    void RefreshPlayers();                                                    // 0xc71850
    void ApplyPlayer(const GSMPlayerData&);                                   // 0xc75710
    bool ReadPlayer(int seat,GSMPlayerData&) const;                           // 0xc758d0
    void ClearReady(GSMGameData&);                                            // 0xc75880
    void ClearSelection();                                                    // 0xc759c0
    void SelectSetting(int index);                                            // 0xc75b20..0xc75c40
    void SelectSeat(int row);                                                 // 0xc75d40
    void OpenPlayer(int seat);                                                // 0xc76a20
    void DisplayOptions(const GSMGameData&);                                  // 0xc76cc0
    void DisplayOption(const std::string& key,const std::string& value,
                       const std::string& control);                           // 0xc77af0
    void ShowExclusionsMark();                                                // 0xc77370
    void ApplyOptions(GSMGameData&,bool initial);                             // 0xc77430
    void AnnounceOption(const std::string& label,const std::string& value);    // 0xc7c060
    Option* FindOption(const std::string& key);                               // 0xc77dd0
    std::string OptionKey(int index) const;                                   // 0xc77e20
    void FillOptionList(int index);                                           // 0xc77ec0
    void SetOption(int selected);                                             // 0xc77f90
    void CycleOption(const std::string& key,bool next);                       // 0xc78080,0xc78160
    void SyncMap();                                                           // 0xc78240
    void CycleMap(bool next);                                                 // 0xc784c0,0xc78640
    void SetAI(int seat,int choice);                                          // 0xc787d0
    void SetTeam(int seat,int team);                                          // 0xc78ce0
    void SetColor(int seat,int color);                                        // 0xc78da0
    void SetFaction(int seat,int faction);                                    // 0xc78ff0
    bool HasOpenDropdown() const;
    void CloseDropdowns();                                                    // 0xc791b0
    std::string ColorFlag(int faction,int index) const;                        // 0xc799a0
    std::vector<std::string> ColorFlags(int faction) const;                   // 0xc79d10
    bool HostRow(int row) const;                                              // 0xc7a2a0
    static std::string FactionName(int faction);                              // 0xc7a390
    bool RequestLaunch();                                                     // 0xc7c6f0
    void StepStart(int index,bool next);                                      // 0xc7d090,0xc7d220
    std::string PositionName(unsigned char index) const;                       // 0xc7d3b0
    void ClearHighlight() { localIndex=99999; }                               // 0xc6d890
    bool SetSession(GameSessionManager* session);                              // 0xc7dc10
    bool RequestMapRefresh();                                                 // 0xc7dc50
    bool Dispatch(SkirmishAction,ui::Element&,const MauiEvent&,const std::string& argument={});
    void Leave();                                                             // 0xc7de70
    void DisplayMap();                                                        // 0xc809d0
    void LockedMap();                                                         // 0xc81000
    void SelectMap(int index);                                                // 0xc812a0
    void FillMapList();                                                       // 0xc81460
    void Disconnected(const std::string&);                                    // 0xc7c240
    void SubmitChat(const std::string&);                                      // 0xc7c3b0
    void AppendChat(const std::string&);                                      // 0xc7c560

    SkirmishMenuHost& host;
    std::shared_ptr<CBackgroundTask> preload;
    ui::Scene* menu=nullptr;
    LuaObject globalOptions;
    std::vector<Option> options;
    int controllerRow=0;                                                      // +0x34
    ui::Element* controllerFocus=nullptr;                                      // +0x38
    ui::Element* contextY=nullptr;
    UICustomAI::PlayerNames names;
    std::map<int,bool> slots;
    Levels levels;
    bool loaded=false,initialized=false,active=false;
    std::string name;
    int mode=0,extra=0;
    ui::Element* dropdownSource=nullptr;                                       // +0xc0
    ui::ListBox playerList,mapList,optionList;
    const SkirmishSetup::Map* map=nullptr;
    bool multiplayer=false,voice=false,changed=false,refreshMap=false,refreshSlots=false;
    bool launchPending=false,connectionLost=false,kicked=false;
    float voiceElapsed=0,pingElapsed=0;
    unsigned localIndex=0;
    bool triggerBlocked=false;                                                // +0x3c
private:
    struct Listeners {
        std::recursive_mutex lock;
        SkirmishMenu* owner=nullptr;
    };
    std::shared_ptr<Listeners> listeners;
    void Signal(const GameSessionManager::Event&);
    void SendChat(const char* text);
    void ReturnToMenu(bool* pending);
    void Microphone(const GSMPlayerData&,bool speaking);
    bool MapAvailable(const SkirmishSetup::Map&) const;
    void SubmitMap(bool clearReady);
    void SubmitGame(const GSMGameData&);
    void SubmitPlayer(const GSMPlayerData&);
    void RemovePlayer(const GSMPlayerData&);
    bool InsertAI(GSMPlayerData&);
    void AppendAIChoices(bool includeChoices);
    void PlayerDropdown(SkirmishAction,ui::Element&,const std::string&);
    void AIDropdown(ui::Element&,const std::string&);                         // 0xc7eaf0
    void PlaceDropdown(ui::Element&,const ui::Element&,int);
    void DropdownArrows(const char*,const std::string&,bool);
    void RefreshOptions();
    void ShowGameOption(ui::Element&,const std::string&);                     // 0xc80460
    void GameOptionSelect(ui::Element&);                                      // 0xc805e0
    void PadAnalog(const MauiEvent&);                                         // 0xc7dec0
    bool PadButton(const MauiEvent&);                                         // 0xc7e660
    void RemoveSeat();
    void SelectFlag(const ui::Element&);                                      // 0xc7d460
    void MuteToggle(const ui::Element&);                                      // 0xc7d640
    void ToggleVoice();                                                       // 0xc7d810
    void SetPlayerReady(const ui::Element&);                                  // 0xc7d8b0
    void ObserveButton();                                                     // 0xc7d9b0
    void SelectAvatar(const ui::Element&);                                    // 0xc7dac0
    void SelectPlayer(unsigned);
    static std::string Text(const LuaObject&,const char*);
    LuaObject ControllerUI() const;
    void SetPositionTexture(ui::Element&,const LuaObject&,bool selected);
    void SetSeatTexture(ui::Element&,bool selected);
    void ControllerRoster(const GSMGameData&);
    void DesktopRoster(const GSMGameData&);
    void RosterTexture(ui::Element*,const char* path);
    void RosterLabel(ui::Element&,const std::string&,bool truncate);
    std::string PlayerLabel(const GSMPlayerData&) const;
    void HidePositions(int first);
    void ConfirmLeave();
    void StartPreload();
    void Warning(const std::string& message,const std::string& ok);
    bool Current() const;
    bool DLC() const;
    void SaveOptions();
    void MouseControls();
    void ControllerControls();
    void VoiceButton();
    void Visible(const char*,bool);
};
} // namespace Moho

#pragma once
#include "BackgroundTask.h"
#include "CustomAINames.h"
#include "FrontendSessionArgs.h"
#include "LuaObject.h"
#include "SkirmishSetup.h"
#include "UIListBox.h"
#include "UISceneTransitions.h"

class GameSessionManager;
struct GSMGameData;
struct GSMPlayerData;
namespace Moho {
struct SkirmishMenuHost {
    lua_State* lua=nullptr;
    bool controller=false;
    ui::SceneTransitions transitions;
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,preload;
    std::function<void(ui::Element&)> refresh;
    std::function<std::string(const char*,const char*)> localize;
    std::function<int(const char*,int)> preferenceInt;
    std::function<std::string(const char*,const char*)> preferenceText;
    const SkirmishSetup* catalog=nullptr;
    std::function<LuaObject(const char*)> preference;
    std::function<void(const char*,const LuaObject&)> storePreference;
    ui::Scene* backdrop=nullptr;
    ui::Element* defaultFocus=nullptr;
    bool* navigation=nullptr;
    bool* navigationChanged=nullptr;
    bool* dlcEnabled=nullptr;
    GameSessionManager* session=nullptr;
    std::function<bool(const GameSessionManager*)> currentSession;
    std::function<void(ui::Element*)> focus;
    std::function<void(bool)> resize,sessionEvents,actions,frameUpdates,speaking;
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
    explicit SkirmishMenu(SkirmishMenuHost& owner) : host(owner) {}             // 0xc6d930
    SkirmishMenu(const SkirmishMenu&)=delete;
    SkirmishMenu& operator=(const SkirmishMenu&)=delete;
    ~SkirmishMenu()=default;                                                   // 0xc6db60
    void Initialize();                                                         // 0xc6dcc0
    void Shutdown();                                                           // 0xc6f1e0
    bool PreloadMovies();                                                      // 0xc6dc70
    void LoadOptions();                                                        // 0xc6dd80
    Levels CopyLevels() const { return levels; }                              // 0xc6d810
    void Close();                                                             // 0xc6f230
    void Open(int mode,int extra);                                            // 0xc6f290
    void Activate(bool,int mode,int extra,const FrontendSessionArgs&);         // 0xc6f300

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
    unsigned localIndex=0;
private:
    bool Current() const;
    bool DLC() const;
    void SaveOptions();
    void MouseControls();
    void ControllerControls();
    void VoiceButton();
    void Visible(const char*,bool);
};
} // namespace Moho

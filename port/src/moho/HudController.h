#pragma once
#include "UISceneTransitions.h"
#include <memory>
#include <utility>

struct lua_State;
struct GSMGameData;
namespace Moho {
class GameLightFx;
class SessionExit;
class UserArmy;
struct SessionPhase;
struct WorldViewFocus;
struct WldSessionLua;
namespace ui {
class SceneRuntime;
class HudTooltip;
class CustomScene;

// The runtime, panel controllers and session outlive the HUD. A panel can
// be absent on one platform while its slot in the event order is retained.
struct HudPanel {
    std::function<void()> initialize,shutdown,refresh;
    std::function<void(float)> update;
    std::function<void(bool)> activate;
    bool requested=false,available=true;
    Scene* scene=nullptr;
    void Initialize() const { if (initialize) initialize(); }
    void Shutdown() const { if (shutdown) shutdown(); }
    void Refresh() const { if (refresh) refresh(); }
    void Tick(float elapsed) const { if (update) update(elapsed); }
    void Activate(bool state) { requested=state;if (activate) activate(state); }
};
struct HudControllerHost {
    explicit HudControllerHost(SceneRuntime& runtime):scenes(runtime) {}
    SceneRuntime& scenes;
    SessionPhase* phase=nullptr;
    SessionExit* exiting=nullptr;
    bool* profileChanged=nullptr;                                             // 0x18f60e0
    bool campaignSummaryVisible=false,multiplayerSummaryVisible=false;
    // Resolve the current primary world view after a session change.
    std::function<WorldViewFocus*()> worldFocus;
    HudPanel construction,research,scoreboard,objectives,menu;
    HudTooltip* tooltip=nullptr;
    lua_State* user=nullptr;
    std::function<std::pair<int,int>()> windowSize;                            // outer window dimensions

    HudPanel strategic,selection,top,hoverInfo,commands,groups,tooltipPanel,transmission;
    HudPanel reticle,idle,movie,campaignSummary,chat,options,saves,challenge;
    HudPanel replayMenu,replay,dialogs,multiplayerSummary;
    CustomScene* custom=nullptr;
    GameLightFx* lights=nullptr;
    std::function<const UserArmy*()> focusArmy;
    std::function<void(bool,bool)> saveOptions;
    std::function<void(Element&)> textureReady;
    bool hasSession=false,replayMode=false,replayFinished=false,controller=false;
    bool hidden=false;                                                        // session +0x560
    Element *topRight=nullptr,*topLeft=nullptr;                               // 0x18f3dd0,0x18f3dcc
    Scene* strategicBackground=nullptr;                                        // 0x18f4e30
    bool pauseBlocked=false;                                                  // session +0x4be
    std::function<void()> resume,showGestures,toggleReplayPause;
    std::function<void(bool)> worldInput;
    Element* defaultLayer=nullptr;                                             // 0x18f2530
};

class HudController {
public:
    explicit HudController(HudControllerHost&);                               // 0xbdfa80
    ~HudController();
    HudController(const HudController&)=delete;
    HudController& operator=(const HudController&)=delete;

    Element layer;                                                            // 0x18f3aa8
    bool blocked=false;                                                       // +0x7d
    bool loadingSave=false;                                                   // +0x84
    bool tipsEnabled=false;                                                   // +0xac
    Element* hover=nullptr;                                                   // +0x88
    std::string tip;                                                          // +0x8c
    float elapsed=-1;                                                         // +0xa8

    void Initialize();                                                        // 0xbdfc00
    void Activate();                                                          // 0xbdfd10
    void Shutdown();                                                          // 0xbdfda0
    void Refresh();                                                           // 0xbdff60
    void Update(float delta);                                                 // 0xbdff80
    void SetNISActive(bool state);                                            // 0xbe00e0
    void RestoreVisibility();                                                 // 0xbe03a0
    void HideForSummary();                                                    // 0xbe0490
    void SetTopVisible(bool state);                                            // 0xbe3f00
    void SetIdleVisible(bool state);                                           // 0xbea3b0
    void ClearMenus();                                                        // 0xbe0b00
    bool PauseBlocked();                                                      // 0xbe0c20
    void BindMenus(WldSessionLua&);
    void UnbindMenus();
    void InitializeResearch();                                                // 0xbe1260
    void ShutdownResearch();                                                  // 0xbe13a0
    SceneTransitions Transitions() const;
    void Exit(int reason);                                                    // 0xbdfa40
    static void GameChanged(const GSMGameData&) {}                            // 0xbdfa70
    void Start();                                                             // 0xbe0920
    bool ShowTip(Element&,const std::string&);                                 // 0xbe0950
    bool HideTip();                                                           // 0xbe0a30
    void RenderTip();                                                         // 0xbe0dd0
    void SceneHidden(const Scene*);                                           // 0xbe0c70
    void SceneShown(const Scene*);                                            // 0xbe0cb0
private:
    HudControllerHost& host;
    void HideStrategic();
    void SetSelectionVisible(bool);                                           // 0xbe7830
    void DismissOptions();
    void DismissMenu();
    void RegisterUpdate();
    void UnregisterUpdate();
    static void OnUpdate();
    static void OnExit(int);
    bool initialized=false,researchOnly=false;
    struct MenuTarget;
    std::shared_ptr<MenuTarget> target;
    static thread_local HudController* current;
};
} // namespace ui
} // namespace Moho

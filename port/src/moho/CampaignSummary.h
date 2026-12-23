#pragma once
#include "LuaBinder.h"
#include "LuaObject.h"
#include "MauiEvent.h"
#include "UIClock.h"
#include "UISceneBindings.h"
#include "UISceneTransitions.h"
#include <memory>

namespace Moho {
class CUserPrefs;
struct CampaignHost;
class SessionExit;
struct SessionPhase;
class UserArmy;
class UserFrameReceiver;
namespace ui { class SceneRuntime; class ObjectiveHud; class SceneMovie; class SceneTextures; }

enum class CampaignSummaryAction { Next,Up,Down,MainMenu,Restart,Analog,Button };

struct CampaignSummaryHost {
    bool controller=false;
    ui::SceneTransitions transitions;
    ui::SceneActions* actions=nullptr;
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<void(ui::Element*)> focus;
    bool* navigation=nullptr;
    std::function<void(bool)> gameplayInput;
    std::function<void()> beforeShow,endPrompt,captureInput,afterSave,pause;
    std::function<void(float)> stopMotors;
    CUserPrefs* prefs=nullptr;
    SessionPhase* phase=nullptr;
    SessionExit* exit=nullptr;
    lua_State* lua=nullptr;
    const LuaObject* scenario=nullptr;
    const ui::ObjectiveHud* objectives=nullptr;
    std::function<std::string(const char* group,const char* key)> text;
    UIClock clock;
    std::function<const UserArmy*()> focusArmy;
    ID3DDeviceResources* device=nullptr;
    ui::SceneTextures* textures=nullptr;
    std::function<ui::SceneMovie*(ui::Element&)> movie;

    std::function<void()> capture,refresh,refreshObjectives;
    std::function<unsigned()> objectiveCount;
    std::function<bool(std::string&)> nextOperation;
    std::function<void(const std::string&)> launch;
    CampaignHost* mission=nullptr;

    // The runtime and its action registry outlive this controller.
    void Attach(ui::SceneRuntime&);
    void Attach(const UserFrameReceiver&);
};

class CampaignSummary {
    CampaignSummaryHost& host;
    std::unique_ptr<CScrLuaBinder> binding;
    bool initialized=false,pad=false;
    void Step(int);
    unsigned ObjectiveCount() const;
    LuaObject Field(const char* module,const char* key) const;
    std::string Text(const char*,const char* group="campaign_summary") const;
    void Quit();
    void Restart();
    void Start();
public:
    explicit CampaignSummary(CampaignSummaryHost& h):host(h) {}                // 0xbbcb40
    ~CampaignSummary();                                                        // 0xbbcbd0
    CampaignSummary(const CampaignSummary&)=delete;
    CampaignSummary& operator=(const CampaignSummary&)=delete;
    ui::Scene* scene=nullptr;                                                  // 0x18f32d8
    int scroll=0;
    std::string operation;
    LuaObject campaign;
    int difficulty=2;
    bool active=false,noNis=false;

    void Register(lua_State*);
    void Register(LuaInitGroups&);                                             // 0xbc1150, 0x1090500
    bool Initialize();                                                         // 0xbbcc90
    void Shutdown();                                                           // 0xbbcdc0
    void Show();                                                               // 0xbc0c40, 0xbc1130
    void Activate(bool);                                                       // 0xbbce20
    void Capture();                                                            // 0xbbd070
    void Refresh();                                                            // 0xbbd5b0
    void RenderObjectives();                                                   // 0xbbf3e0
    bool NextOperation(std::string& next) const;                               // 0xbbf990
    bool LaunchNext(const std::string& next);                                 // 0xbc08a0
    bool Dispatch(CampaignSummaryAction,const MauiEvent&);                             // 0xbc0c50..0xbc1090
};
} // namespace Moho

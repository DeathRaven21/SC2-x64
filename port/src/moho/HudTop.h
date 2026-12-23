#pragma once
#include "HudController.h"
#include "HudMap.h"
#include "gpg/Time.h"

namespace Moho {
class CameraImpl;
class CUserPrefs;
class ResearchActions;
class WorldViewTracking;
class STIMap;
class UserWorldInput;
class UserFrameReceiver;
struct WorldController;

namespace ui {
class ObjectiveHud;
class SceneDisplay;

// All services belong to the current player. The private profile and archive
// lookup are optional, independent of one another and never opened here.
struct HudTopHost {
    explicit HudTopHost(HudControllerHost&);
    HudControllerHost& hud;
    SceneTransitions transitions;
    CUserPrefs* preferences=nullptr;
    CameraImpl* camera=nullptr;
    WorldViewTracking* tracking=nullptr;
    ObjectiveHud* objectives=nullptr;
    ResearchActions* research=nullptr;
    std::string mapPath;
    std::function<bool(const char*)> exists;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    SceneWidgetStorage::Draw draw=nullptr;
};

struct HudTopFrame {
    const STIMap* terrain=nullptr;
    UserArmy* army=nullptr;
    const WorldController* input=nullptr;
    int tick=0;
    float fraction=0;
    bool recording=false;
};

class HudTop {
public:
    explicit HudTop(HudTopHost&);                                              // 0xbe37f0
    ~HudTop();                                                                 // 0xbe3870
    HudTop(const HudTop&)=delete;
    HudTop& operator=(const HudTop&)=delete;
    void SetMini(CMauiControl* owner) { map.mini=owner; }                      // 0xbe4af0
    CMauiControl* Mini() const { return map.mini; }                             // 0xbe37d0
    bool ObjectiveAdded() const;                                               // 0xbe37e0
    bool Initialize();                                                         // 0xbe3880
    void Attach(Scene&); // the main HUD already owns the packed scene
    void Resize();                                                             // 0xbe3e20
    void Shutdown();                                                           // 0xbe3eb0
    void Update(const HudTopFrame&);                                           // 0xbe3fa0
    void Update(const UserFrameReceiver&,const STIMap*,const UserWorldInput&,bool recording=false);
    void NetworkLost();                                                        // 0xbe4be0
    void Message(const std::string&);                                          // 0xbe4dd0
    HudMap map;
private:
    enum Id { OpenMenu,OpenResearch,ToggleMap };
    struct Lease { HudTop* owner; };
    HudTopHost& host;
    gpg::time::Timer timer{gpg::time::GetTicks()};
    std::shared_ptr<Lease> lease;
    unsigned bound=0;
    bool owned=false;
    SceneDisplay* display=nullptr;
    SceneWidgetStorage::Draw previousDraw=nullptr,installedDraw=nullptr;
    Element *image=nullptr,*idle=nullptr,*objective=nullptr,*cap=nullptr;
    Element *paused=nullptr,*tracking=nullptr,*voice=nullptr;
    gpg::Rect2i area{};
    bool alert=false;
    float duration=0,elapsed=0;
    void SetInfo(const std::string&);                                          // 0xbe4df0
    void UpdateMap(const STIMap&);
    void UpdateInfo();
    void Register(Id);
    void Bind(Scene&,bool);
    void Unregister();
    static void ResizeActive();                                               // 0xbe5070
    bool Action(Id,const MauiEvent&);
};
} // namespace ui
} // namespace Moho

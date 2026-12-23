#pragma once
#include "ObjectivePanel.h"

namespace Moho {
class UserFrameReceiver;
namespace ui {
class SceneActions;
class SceneRuntime;
class ScenePainter;
struct ConstructionTip;

struct HudTooltipHost {
    lua_State* lua=nullptr;
    bool controller=false,hidden=false;
    const UserFrameReceiver* frames=nullptr;
    SceneTransitions transitions;
    SceneActions* actions=nullptr;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<float(const Element&,const char*)> measure;
    void Attach(SceneRuntime&,const ScenePainter* painter=nullptr);
};

// ObjectiveTooltip retains the common large panel and current layout.
// Its active flag is the close-button group at +0xe5. The preceding
// byte is the visibility request, retained even while the UI is hidden.
class HudTooltip final : public ObjectiveTooltip {
public:
    explicit HudTooltip(HudTooltipHost& owner):host(owner) {}                  // 0xc18f00
    ~HudTooltip() { Shutdown(); }
    HudTooltip(const HudTooltip&)=delete;
    HudTooltip& operator=(const HudTooltip&)=delete;
    bool Initialize();                                                         // 0xc19040
    void Attach(Scene&);                                                       // borrow an already loaded HUD
    void Shutdown();                                                          // 0xc191f0
    void Update(float elapsed);                                                // 0xc19220
    void Show(bool requested);                                                 // 0xc19260
    bool CloseRequest();                                                       // 0xc19d70
    void Move(const Control& anchor,int x,int y);                              // 0xc192c0
    Placement Bounds() const;                                                  // 0xc19380
    void SetText(const std::string&);                                          // 0xc193a0
    void Fit();                                                               // 0xc196e0
    void UseBackground();                                                     // 0xc19a10
    void UseBuild();                                                          // 0xc19ae0
    void UseSimple();                                                         // 0xc19c50
    void SetBuild(const ConstructionTip&,unsigned shortColor);
    bool BuildVisible() const;                                                 // 0xc19d50
    float fade=0,opacity=0;                                                    // +4,+8
    bool requested=false;                                                     // +0xe4
    Placement background{},build{},simple{},close{};
    Element *closeGroup=nullptr,*closeButton=nullptr;
    std::array<Element*,8> costs{};                                            // +0x14..+0x30
private:
    HudTooltipHost& host;
    bool started=false,loaded=false;
    void Select(const char*,const char*,Placement);
    void Bind();
};
} // namespace ui
} // namespace Moho

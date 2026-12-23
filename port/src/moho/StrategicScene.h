#pragma once
#include "StrategicMarkers.h"
#include "StrategicUnitListeners.h"
#include "UISceneTransitions.h"

namespace Moho {
class UIReticleManager;
namespace ui { class SceneActions; class SceneRuntime; struct SceneAnimations; }

struct StrategicSceneHost {
    lua_State* lua=nullptr;
    ui::SceneStackHost* owner=nullptr;
    ui::SceneActions* actions=nullptr;
    ui::SceneTransitions transitions;
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<ui::SceneAnimations*(ui::Scene*)> animations;
    StrategicProjection projection;
    StrategicView::TriggerSample trigger;
    const draw::Camera* camera=nullptr;
    std::function<float()> distance;
    bool hidden=false,cursorBlocked=false;
    UIReticleManager* reticle=nullptr;

    void Attach(ui::SceneRuntime&);
};

// The view owns unit membership and the two enable flags. The host owns the
// real scene stack. Both must outlive this binding, including any pending
// fade. A completed fade from a previous session is ignored.
class StrategicScene {
public:
    StrategicScene(StrategicView&,StrategicSceneHost&);                         // 0xc164b0
    ~StrategicScene();                                                         // 0xc16540
    StrategicScene(const StrategicScene&)=delete;
    StrategicScene& operator=(const StrategicScene&)=delete;
    bool Initialize();                                                        // 0xc16590
    void Shutdown();                                                          // 0xc16980
    void Update();                                                            // 0xc16bc0
    bool Shown() const;                                                       // 0xc17880
    void Fade(bool);                                                          // 0xc178a0
    ui::Element* Widget(const StrategicClump&) const;
    ui::Scene* Foreground() const { return foreground; }
    ui::Scene* Background() const { return background; }
    const auto& Sounds() const { return sounds; }
    const SSTIArmyVariableData* Army() const { return army; }
private:
    StrategicView& view;
    StrategicSceneHost& host;
    StrategicUnitListeners listeners;
    StrategicLayer front,back;
    ui::Scene *foreground=nullptr,*background=nullptr;
    std::unique_ptr<StrategicMarkers> markers;
    std::map<std::string,std::string> sounds;
    const SSTIArmyVariableData* army=nullptr;
    std::shared_ptr<bool> active;
    decltype(StrategicView::onHide) savedHide;
    decltype(StrategicView::onChange) savedChange;

    const SSTIArmyVariableData* FocusArmy() const;
    void Change(StrategicView::Change,const StrategicClump&);
    void ClearClumps();                                                       // 0xc18030
    void Visible(ui::Scene&,bool);
    void ReadSettings(lua_State*);
};
} // namespace Moho

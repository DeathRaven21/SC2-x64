#pragma once
#include "ConstructionOrders.h"
#include "ConstructionCargo.h"
#include "UISceneRadio.h"
#include "UISceneTransitions.h"
#include "UserUnit.h"
#include "gpg/fastvector.h"

namespace Moho { class SpatialTree; struct WorldCamera; }

namespace Moho::ui {
class SceneTicks;
struct HudMap;
struct ObjectiveController;
enum class ConstructionAction {
    Button,Analog,Next,Previous,Build,Select,Deselect,Queue,ShowTip,HideTip,Repeat,Pause,Tab
};

struct ConstructionHost {
    bool controller=false;
    SceneTransitions transitions;
    SceneRadio radio;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,unbind;
    std::function<void(const char*,ConstructionAction)> bind;
    lua_State* lua=nullptr;
    bool hidden=false;                                                         // session +0x560
    ObjectiveController* input=nullptr;
    Element* world=nullptr;
    HudMap* hud=nullptr;
    std::function<void(bool)> selection;                                        // 0xbe59d0
    std::function<void(bool)> allowInput;                                       // UI window +0x5c
};

// A player owns the controller. Its scene and all resolved elements belong
// to the scene stack, while each selection uses the unit's weak links.
class ConstructionController {
public:
    struct Slot {
        Element *button=nullptr,*icon=nullptr,*idle=nullptr,*background=nullptr; // 0xbd0190
    };
    struct Cargo {
        unsigned count=0;
        UserSelection passengers;
    };

    explicit ConstructionController(ConstructionHost& value) : host(value) {}  // 0xbd0220
    ConstructionController(const ConstructionController&)=delete;
    ConstructionController& operator=(const ConstructionController&)=delete;
    void Initialize();                                                        // 0xbd0410
    void Shutdown();                                                          // 0xbd09f0

    void Activate(bool);                                                       // 0xbd0ad0
    void ResetBuildMode() const;                                               // 0xbdbff0

    UserUnit* HoverBuilder(UserOrderContext&) const;                            // 0xbd1210
    UserSelection RefreshBuilders(UserOrderContext&);                          // 0xbd1250
    UserSelection RefreshBuilders(UserOrderContext&,const UserSelection&);     // 0xbd1330
    UserUnit* CurrentBuilder(UserOrderContext&);                               // 0xbd1740
    bool Available(UserOrderContext&,bool selection);                          // 0xbd17d0

    struct Presentation {
        std::function<void()> tabs;                                            // 0xbd4770
        std::function<void(UserUnit*)> strip;                                  // 0xbd2a90
        std::function<void()> hotkeys;                                         // 0xbd5860
        std::function<bool(UserUnit*,unsigned)> radial;                         // 0xbd1ab0
        std::function<void(unsigned,UserUnit*)> cycle;                          // 0xbd2470
    };
    void Present(UserOrderContext&,UserUnit*,const Presentation&);             // 0xbd1840
    void SelectionChanged(UserOrderContext&,const UserSelection&,const Presentation&); // 0xbd1920

    void ShowStrip(UserUnit*,const Presentation&);                             // 0xbd2990
    void RefreshCargo(const UserOrderContext&,const STIAttachments&);           // 0xbd371b
    unsigned ChoiceCount(UserOrderContext&);                                    // 0xbd42b0
    void NextStrip(UserOrderContext&,const Presentation&);                     // 0xbd4250
    void PreviousStrip(UserOrderContext&,const Presentation&);                 // 0xbd4280
    void SelectTab(UserOrderContext&,ConstructionTab,const Presentation&,       // 0xbd4610
                   ID3DDeviceResources* device=nullptr,SceneTextures* textures=nullptr);

    using BuilderList=gpg::fastvector_n<UserUnit*,100>;                       // 0xbdce50
    BuilderList BuilderOrder(UserOrderContext&,const SpatialTree&);             // 0xbd82c0
    void ShowBuilders(UserOrderContext&,const SpatialTree&,                    // 0xbd8490
                      ID3DDeviceResources* device=nullptr,SceneTextures* textures=nullptr);
    void CycleBuilder(UserOrderContext&,const SpatialTree&,bool previous,      // 0xbd9370
                      const Presentation&,WorldCamera* camera=nullptr);

    void ToggleRepeat(UserOrderContext&);                                      // 0xbd9860
    void TogglePause(UserOrderContext&);                                       // 0xbd9ad0
    void PauseAll(UserOrderContext&,const SpatialTree&,bool pause);            // 0xbd9db0

    using BuildSlots=std::array<ConstructionBar::Action,10>;
    construction::Result BuildSlot(UserOrderContext&,UserSelection&,RUnitBlueprint*,int quantity,
                                   const BuildSlots&,const construction::BuildFeedback&); // 0xbd9fd0
    construction::Result Construct(UserOrderContext&,UserSelection&,RUnitBlueprint*,Element*,
                                   int quantity,const construction::BuildFeedback&);       // 0xbda0a0

    bool ContextQueue(UserOrderContext&,const Element& button,const MauiEvent&);  // 0xbdb680

    struct Updates {
        std::function<void()> queue;                                           // 0xbd6c40
        std::function<void(Element&,const std::string&)> label;                 // 0xb1b3d0
        std::function<void()> builderStrip;                                    // 0xbd8490
        const SpatialTree* world=nullptr;
        ID3DDeviceResources* device=nullptr;
        SceneTextures* textures=nullptr;
    };
    void Update(UserOrderContext&,const Updates&);                             // 0xbd0d40

    struct RadialView {
        Updates updates;
        SceneTicks* ticks=nullptr;
        ID3DDeviceResources* device=nullptr;
        SceneTextures* textures=nullptr;
        std::function<void(Element&)> refresh;
    };
    bool ShowRadial(UserOrderContext&,UserUnit*,unsigned page,const RadialView&); // 0xbd1ab0
    void CycleRadial(UserOrderContext&,bool previous,UserUnit*,const RadialView&); // 0xbd2470
    Presentation RadialPresentation(UserOrderContext&,const RadialView&);

    ConstructionHost& host;
    Scene* scene=nullptr;
    bool pending=false,active=false;
    UserSelection builders;
    ScopedWeakPtr<UserEntity> selected;
    unsigned page=0,offset=0;
    Element* unitCap=nullptr;
    std::array<Slot,5> slots{};
    ConstructionTab tab=ConstructionTab::Units;
    std::map<std::string,Cargo> cargo;                                         // 0xbdca00
    bool restoreSecondary=false,restoreRotation=false;
    std::string iconDirectory;
    Element* background=nullptr;
    ConstructionBar bar;
    std::array<RUnitBlueprint*,8> radialItems{}; // original item +0x50 is a pointer
private:
    void RefreshStrip(UserUnit*,const Presentation&);
    void ToggleQueue(UserOrderContext&,ConstructionBar::Kind);
    BuilderList GatherBuilders(UserOrderContext&,const SpatialTree&) const;
};
} // namespace Moho::ui

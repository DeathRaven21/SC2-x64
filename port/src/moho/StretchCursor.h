#pragma once
#include "LuaBinder.h"
#include "LuaObject.h"
#include "UserOrder.h"
#include "WorldViewGestures.h"
#include <array>

namespace Moho {
class UserWorldInput;
class IArmy;
class StrategicView;
struct StrategicClump;
struct WorldCursor;
struct WorldOrderEvent;
namespace ui { class SceneRuntime; class ConstructionController; }

struct ReticleHost {
    lua_State* lua=nullptr;
    UserWorldInput* world=nullptr;
    StrategicView* strategic=nullptr;
    std::function<ui::Element*(const StrategicClump&)> widget;
    std::function<void(ui::Element&,const MauiEvent&)> dispatch;
    ID3DDeviceResources* device=nullptr;
    ui::SceneTextures* textures=nullptr;
    bool restrictTarget=true;                                                 // 0x151deed
    const LuaObject* hudOrders=nullptr;                                       // 0x18f3528
    ui::ConstructionController* construction=nullptr;
    std::function<WorldOrderEvent(const WorldCursor&)> context;
    std::function<bool()> available;
    std::function<unsigned()> refreshBuilders;
    std::function<draw::Point2(gpg::Vector3)> project,projectButton;
    int viewMode=0;                                                           // controller +0x830
    float dashScroll=1;                                                       // 0x151df1c
    struct Input {
        bool a=false,x=false,y=false,shift=false;
        unsigned char trigger=0;                                              // 0x18f2557
        bool right=false;
    } input;
    std::function<bool(const UserUnit&,const UserEntity&)> canAttack;
    std::function<void(const UserSelection&,const SUnitCommand&,bool)> issueAttack;
    bool controller=false,hidden=false;                                        // 0x18ca540, session +0x560
    unsigned width=0,height=0;
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    void Attach(ui::SceneRuntime&);
};

// The current user VM and the scene runtime own the script state and
// controls. Destroy the manager before releasing either owner.
class UIReticleManager {
    ReticleHost& host;
    LuaObject reticle,orders;
    UserSelection previous;
    int areaMode=0;
    bool Overlay() const;
    const IArmy* FocusArmy() const;
    const IArmy* Owner(const UserEntity&) const;
    void Dash(bool enemy);
    void UpdateLine();
    void UpdateIcon(const WorldOrderEvent&);
    void FloatButton(const UserEntity&);
    lua_State* bound=nullptr;
    std::unique_ptr<CScrLuaBinder> binding;
    void Unbind();
public:
    explicit UIReticleManager(ReticleHost&);                                   // 0xc04400
    ~UIReticleManager();                                                       // 0xc04570
    UIReticleManager(const UIReticleManager&)=delete;
    UIReticleManager& operator=(const UIReticleManager&)=delete;

    WorldViewPanel panel;                                                      // +4, +0xc, +0xdc
    ui::Element* stretch=nullptr;
    ui::Element *buttonA=nullptr,*buttonX=nullptr,*buttonY=nullptr,*floatingY=nullptr;
    std::array<ui::Element*,4> pointers{};
    ui::Element *icon=nullptr,*unselected=nullptr,*selected=nullptr,*attack=nullptr;
    std::array<ui::Element*,4> overlays{};
    unsigned mode=0,pointer=0;
    struct Buttons {                                                          // 0xc043b0
        ui::Element *base=nullptr,*a=nullptr,*x=nullptr,*y=nullptr;
    };
    std::array<Buttons,4> buttons{};
    ui::Element* connector=nullptr;
    ui::Element* overlayTarget=nullptr;
    float floatOffset=0,upAlpha=0,downAlpha=0,disabledAlpha=0;
    // The image starts with two green brushes. The bundled Lua settings
    // replace the attack color when a session initializes.
    struct PaintSettings {
        unsigned selectColor=0xff00ff00,attackColor=0xff00ff00;
        float minRadius=10,maxRadius=20,minZoom=10,maxZoom=400,delay=250;
        std::array<float,4> color{};
        float radius=0;
    } paint;
    ScopedWeakPtr<UserEntity> target;
    unsigned cursorId=0x80000000u;
    UserSelection painted;
    bool Initialize();                                                        // 0xc046b0
    void Update(float elapsed);                                               // 0xc051d0
    void UpdateController();                                                  // 0xc06070
    void Shutdown();                                                          // 0xc051a0
    void Enable(bool);                                                        // 0xc06c60
    bool Visible() const { return panel.visible; }                             // 0xc04370
    int AreaMode() const;                                                     // 0xc04380
    void PaintArea();                                                         // 0xc05830
    void SetArea(int request);                                                // 0xc06fb0
    static std::array<float,4> PaintColor(unsigned color);                     // 0xc06f50
    ui::Element* Widget() const { return overlayTarget; }                      // 0xc04390
    UserEntity* Target() const { return target.Get(); }                        // 0xc043a0
    unsigned Pointer() const { return pointer; }                               // 0xc043c0
    void Register(lua_State*);
    void Register(LuaInitGroups&);                                            // 0xc07340
    void Center();                                                            // 0xc05570
    void Position(int x,int y);                                               // 0xc056f0
    bool SetTarget(UserEntity*);                                              // 0xc06cb0
    bool IsEnemy() const;                                                     // 0xc06e30
    bool HasEnemyTarget() const;                                              // 0xc073a0
    void ActivateOverlay();                                                   // 0xc06e80
    void ClearOverlay() { overlayTarget=nullptr; }                             // 0xc06ef0
    void ResetDash() { Dash(false); }                                         // 0xc06f00
    static bool SameSelection(UserSelection&,UserSelection&);                 // 0xc07400
    const LuaObject& ReticleSettings() const { return reticle; }
    const LuaObject& Orders() const { return orders; }
};
} // namespace Moho

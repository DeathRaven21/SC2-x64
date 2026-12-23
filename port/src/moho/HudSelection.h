#pragma once
#include "HudController.h"
#include "HudUnitCommand.h"
#include "SelectionBar.h"
#include <array>

namespace Moho::ui {
struct HudSelectionHost {
    // The PC painter can lend a loaded scene without a second SceneRuntime.
    HudSelectionHost()=default;
    explicit HudSelectionHost(HudControllerHost&);
    HudControllerHost* hud=nullptr;
    bool Controller() const { return hud && hud->controller; }
    SceneTransitions transitions;
    UserOrderContext* client=nullptr;
    ScenePainter* painter=nullptr;
    const LuaObject* orders=nullptr;
    bool* navigation=nullptr;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,sound;
    std::function<void(const UserSelection&,bool)> submit;
    std::function<HudUnitCommand(const UserUnit&)> command;
    std::function<std::string(unsigned)> commandIcon;
};

// A PC page shows ten blueprint groups. The controller maintains a cursor
// and a separate window of six rows inside the same ordered group list.
class HudSelection {
public:
    HudSelection(HudSelectionHost&,SelectionBar&);                             // 0xbe51d0
    ~HudSelection();                                                           // 0xbe5270
    HudSelection(const HudSelection&)=delete;
    HudSelection& operator=(const HudSelection&)=delete;
    bool Initialize();                                                         // 0xbe52b0
    void Attach(Scene&);
    void Shutdown();                                                           // 0xbe5980
    void Show(bool);                                                           // 0xbe59d0
    void StartNavigation();                                                    // 0xbe5a40
    void StopNavigation();                                                     // 0xbe5a90
    bool Refresh();                                                            // 0xbe6530
    bool Refresh(const UserSelection&);                                       // 0xbe65b0
    void Move(bool right);                                                     // 0xbe76d0
    void Confirm();
    bool Activate(const SelectionBar::Action&,bool rightClick);
    unsigned Selected() const { return host.Controller()?selected:bar.Offset(); }
    void Select(unsigned i) { selected=i; }                                    // 0xbe5120
    unsigned First() const { return first; }                                   // 0xbe5130
    void SetFirst(unsigned i) { first=i; }                                      // 0xbe5140
    bool Navigating() const { return navigating; }                             // 0xbe5170
    UserUnit* Tooltip() const { return bar.Tooltip(); }                         // 0xbe5180
    void SetTooltip(UserUnit* unit) { bar.hover.Set(unit); }                    // 0xbe5190
    int NavigationInset() const { return inset; }
    Scene* Panel() const { return panel; }

private:
    enum Id { ScrollLeft,ScrollRight,Unit,Enter,Leave };
    enum Part { Normal,Highlight,HighlightOrder,Minimized,Order,OrderButton,HighlightIcon,
                Icon,HighlightCount,Count,Parts };
    using Row=std::array<Element*,Parts>;
    struct Lease { HudSelection* owner; };
    HudSelectionHost& host;
    SelectionBar& bar;
    std::shared_ptr<Lease> lease;
    Scene* panel=nullptr;
    unsigned bound=0;
    bool owned=false;
    unsigned selected=0,first=0;
    std::array<Row,6> rows{};                                                 // 0xbe51a0
    bool navigating=false;
    int inset=0;
    void Bind(Scene&,bool);
    void Dispatch(Id,Element&,const MauiEvent&);
    void PaintController();                                                    // 0xbe6a20
    void SetImage(Element*,const std::string&);
    std::string CommandIcon(unsigned);
    void Submit(const UserSelection&);
    void Click(const UserSelection&,bool rightClick);
};
} // namespace Moho::ui

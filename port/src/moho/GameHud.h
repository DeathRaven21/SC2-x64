#pragma once
#include "HudStatus.h"
#include "HudCommandBar.h"
#include "HudCommandControls.h"
#include "HudCommandScene.h"
#include "UISceneTextures.h"
#include "ConstructionBar.h"
#include "SelectionBar.h"
#include "UISceneDraw.h"
#include <array>
#include <memory>

namespace Moho {
class UIDialog;
class CUserPrefs;
struct WorldCamera;
class UserFrameReceiver;
class UserOrderContext;
namespace ui {

struct GamePauseHost;
class GamePauseMenu;

// The widgets come from the PC scene files. A host supplies the active
// camera image and routes script actions into its local player session.
class GameHud {
    ScenePainter painter;
    Scene top,menu,dialog,commands,builders,tray,selected;
    ConstructionBar production;
    SelectionBar groups;
    HudStatus status;
    bool mapOpen=false,fireOptions=false;
    int width=0,height=0;
    unsigned focus=~0u;
    bool liveCounters=false;
    std::array<std::vector<unsigned>,6> idle;
    std::vector<unsigned> fireSelection;
    int fireState=3;
    std::string error;
    HudCommandBar extras;
    HudCommandHost commandHost;
    HudCommandScene commandLayout{commandHost};
    std::map<std::string,CommandAction> commandActions;
    SceneTextures orderIcons;
    struct Panels;
    std::unique_ptr<Panels> panels;
    bool LoadCommands(lua_State*);

    void Orders(const UserOrderContext&);
    bool Builders(UserOrderContext&,UserFrameReceiver&);
    void Resources(const UserOrderContext&,const UserFrameReceiver&,float fraction,float elapsed);
public:
    explicit GameHud(ID3DDeviceResources&);
    ~GameHud();
    void UseSystemClockForResources() { liveCounters=true; }
    void SetOrderInstaller(std::function<void()> fn) { commandHost.installOrderHandler=std::move(fn); }
    void Resize(int width,int height);
    bool Load(lua_State*,int width,int height);
    bool Load(lua_State*,int width,int height,bool localFiles);
    bool Load(lua_State*,int width,int height,bool localFiles,const CUserPrefs*);
    bool Update(UserOrderContext&,UserFrameReceiver&,bool paused,float fraction,float elapsed,
                WorldOrderServices* services=nullptr);
    void ToggleMap();
    GamePauseHost& PauseHost();
    GamePauseMenu& PauseMenu();
    UIDialog& PauseDialog();
    bool HandleMenu(const Element&,const Action&,int keyCode=1);
    void ShowMenu(bool);
    void ConfirmExit(bool);
    void ToggleFireOptions();
    void CycleFire(UserOrderContext&);
    bool HandleCommand(const Element&,const Action&,UserOrderContext&);
    void ChooseFire(const std::string&,UserOrderContext&);
    bool ShowingFireOptions() const { return fireOptions; }
    bool ConfirmingExit() const { return dialog.visible; }
    bool MenuVisible() const { return menu.visible; }
    bool TopVisible() const;
    bool MapVisible() const { return TopVisible() && mapOpen; }
    bool CommandsVisible() const { return commands.visible; }
    bool KeepsWorldHover(const Element* focus) const;
    bool WheelToWorld(const Element& focus) const;
    gpg::Rect2f MapRect() const;
    const HudStatus& Status() const { return status; }
    const std::string& Error() const { return error.empty()?painter.Error():error; }

    ScenePainter& Painter() { return painter; }
    ConstructionBar& Production() { return production; }
    Scene& ProductionScene() { return tray; }
    const HudCommandBar& ExtraOrders() const { return extras; }
    SelectionBar& Groups() { return groups; }
    bool SelectGroup(const SelectionBar::Action&,bool rightClick=false);
    bool SelectionVisible() const { return selected.visible; }
    bool OnSelection(int x,int y) const;
    const Element* SelectionDoubleClick(const Element* hit,int x,int y) const;
    const Element& RolloverTarget(const Element& button,int x,int y) const;
    void SelectionPointer(const Element* hit,bool press,bool release);
    void AbilityPointer(const Element* hit,bool press,bool release);
    bool ProductionVisible() const { return tray.visible; }
    bool OnProduction(int x,int y) const;
    const Element* At(int x,int y) const;
    Element* Find(const char* name) const;
    void GoToBuilder(const Element&,WorldCamera&);
    const std::vector<unsigned>& BuildersFor(const Element&) const;
    // The campaign's research and objective scenes precede the pause menu.
    bool DrawMain(PrimBatcher&,const ScenePainter::State&,bool padCommands=false);
    bool DrawIdleBuilders(PrimBatcher&,const ScenePainter::State&);
    bool DrawModal(PrimBatcher&,const ScenePainter::State&);
    bool Draw(PrimBatcher&,const Element* hover,const Element* pressed,
              const std::function<bool(const Element&)>& surface,bool padCommands=false);
};
} // namespace ui
} // namespace Moho

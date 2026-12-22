#pragma once
#include "MatchmakingCatalog.h"
#include "MatchmakingInbox.h"
#include "MatchmakingRows.h"
#include "UISceneRadio.h"
#include "UISceneTicks.h"
#include "UISceneTransitions.h"

namespace Moho {
enum class MatchmakingAction { Analog,Button };

struct MatchmakingHost {
    explicit MatchmakingHost(ui::SceneTicks& state) : ticks(state) {}
    ui::SceneTicks& ticks;
    ui::SceneRadio radio;
    ui::SceneTransitions transitions;
    bool controller=false;
    lua_State* lua=nullptr;
    CVirtualFileSystem* files=nullptr;
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,unbind;
    std::function<void(const char*,MatchmakingAction)> bind;
    std::function<void(bool)> frameUpdates,setDialogVisible;
    std::function<std::string(const char*,const char*)> localize;
};

class MatchmakingMenu {
public:
    explicit MatchmakingMenu(MatchmakingHost& host) : h(host) {}              // 0xc45020
    MatchmakingInbox inbox;
    MatchmakingCatalog catalog;
    MatchmakingRows rows;
    bool ranked=false;
    void Initialize();                                                        // 0xc453e0
    void Shutdown();                                                          // 0xc45a10
    void Activate(bool);                                                      // 0xc46c30
    void NextOption(bool forward);                                            // 0xc46f90
    void SelectPlayer(const ui::Element&);                                    // 0xc46f00
    void HideSelection();                                                     // 0xc471c0
    void Update() { inbox.Dismiss(h.setDialogVisible); }
    static bool Dispatch(MatchmakingAction,const MauiEvent&);                // 0xc47210,0xc47270
    bool Initialized() const { return initialized; }
    bool Active() const { return active; }
    int CurrentOption() const { return option; }
    int CurrentPlayer() const { return player; }
    ui::Element* SavedFocus() const { return previous; }

private:
    MatchmakingHost& h;
    struct Choice {
        ui::Element* panel=nullptr;
        ui::Element* group=nullptr;
        ui::Element* any=nullptr;
        ui::Element* marker=nullptr;
        ui::Element* buttons[4]{};
    } choices[3]{};
    ui::Scene* scene=nullptr;
    ui::Element* previous=nullptr;
    ui::Element *title=nullptr,*help=nullptr,*options=nullptr,*matchInfo=nullptr,*search=nullptr;
    ui::Element *infoLabel=nullptr,*status=nullptr,*players=nullptr,*teams[2]{};
    ui::Element *accept=nullptr,*modeLabel=nullptr;
    bool initialized=false,active=false;
    bool flag218=false,flag21a=false;
    int option=0,player=1;

    void ResetOptions();                                                      // 0xc45a50
    void HighlightOption();
    void ClearBindings();
    std::string Text(const char* key) const;
};
} // namespace Moho
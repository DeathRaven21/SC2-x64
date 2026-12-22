#pragma once
#include "FrontendMenuHost.h"
#include "GSMPlayerData.h"
#include "MauiEvent.h"

namespace Moho {
class SkirmishMenu;
enum class SkirmishPlayerAction { Analog,Button };
struct SkirmishPlayerMenuHost : FrontendMenuHost<SkirmishPlayerAction> {
    SkirmishMenu* skirmish=nullptr;
    std::function<ui::Element*()> currentFocus;
    std::function<void(const GSMPlayerData&)> applyPlayer;
    std::function<void(int)> removeSeat;
    std::function<void(const char*)> selectionSound;
    std::function<void(bool)> cycle;
    std::function<void()> display;
};

// Controller popup edits a private player copy. A newly inserted AI is
// reserved in the parent session until the user confirms or cancels.
class SkirmishPlayerMenu {
public:
    explicit SkirmishPlayerMenu(SkirmishPlayerMenuHost& owner) : host(owner) {} // 0xc85cb0
    SkirmishPlayerMenu(const SkirmishPlayerMenu&)=delete;
    SkirmishPlayerMenu& operator=(const SkirmishPlayerMenu&)=delete;
    ~SkirmishPlayerMenu()=default;                                             // 0xc85d30
    void Initialize();                                                         // 0xc85d70
    void Shutdown();                                                           // 0xc85e40
    void Activate(bool show);                                                  // 0xc85e80
    void CancelAdded();                                                        // 0xc85fb0
    void Open(int mode,const GSMPlayerData&,bool added);                       // 0xc85fe0
    void Display();                                                           // 0xc86030
    void Select(ui::Element*);                                                 // 0xc87050
    void Cycle(bool reverse);                                                 // 0xc872c0
    void Confirm();                                                            // 0xc877a0
    bool Dispatch(SkirmishPlayerAction,const MauiEvent&);                      // 0xc87810,0xc87970

    SkirmishPlayerMenuHost& host;
    ui::Scene* menu=nullptr;
    int mode=0;
    GSMPlayerData player;
    ui::Element *previousFocus=nullptr,*selected=nullptr;
    bool initialized=false,active=false,added=false;
private:
    void Unbind();
    void Highlight(ui::Element*,bool);
    void Team(bool reverse);                                                  // 0xc87330
    void Faction(bool reverse);                                               // 0xc87390
    void Color(bool reverse);                                                 // 0xc87500
    void Difficulty(bool reverse);                                            // 0xc87630
};
} // namespace Moho

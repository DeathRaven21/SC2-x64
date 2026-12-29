#pragma once
#include "MauiEvent.h"
#include "UISceneTransitions.h"
#include <array>
#include <functional>

namespace Moho {
enum class DialogAction { First,Second,Third,Controller };

struct DialogRequest {
    const char* text="";
    // Absence and an empty string differ for the desktop buttons.
    std::array<const char*,3> labels{};
    std::array<std::function<void()>,3> callbacks{};
    bool tutorial=false,waiting=false,pause=false;
};

struct DialogHost {
    bool controller=false,blocked=false,controllerBlocked=false;
    ui::SceneTransitions transitions;
    std::function<ui::Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,unbind,play;
    std::function<void(const char*,DialogAction)> bind;
    std::function<void(ui::Scene*)> raise;
    std::function<ui::Element*()> focused;
    std::function<void(ui::Element*)> focus;
    ui::Element* worldView=nullptr;
    std::function<void()> restoreWorld;
    std::function<void(bool)> requestPause;
};

// The frontend's dialog, tutorial tip and controller wait animation all
// share one set of response callbacks.
class UIDialog {
    DialogHost& host;
    ui::Scene *normal=nullptr,*tutorial=nullptr,*wait=nullptr;
    bool open=false,initialized=false,useTutorial=false,pause=false;
    unsigned step=0;
    float remaining=0;
    std::array<std::function<void()>,3> responses;
    ui::Element* previous=nullptr;
    void Progress(unsigned active);
public:
    explicit UIDialog(DialogHost& h) : host(h) {}                             // 0xc87af0
    ui::Scene* Current() const { return useTutorial?tutorial:normal; }          // 0xc87ad0
    void Initialize();                                                        // 0xc87b50
    void Shutdown();                                                          // 0xc87d80
    void Update(float);                                                       // 0xc87df0
    void SetVisible(bool);                                                    // 0xc87f20
    void Show(const char* text) { DialogRequest r;r.text=text;Show(r); }       // 0xc88060
    void Show(const DialogRequest&);                                          // 0xc88080
    void SetWaiting(bool);                                                    // 0xc886c0
    void Press(unsigned);                                                     // 0xc887e0..0xc88820
    bool Dispatch(DialogAction,const MauiEvent&);                             // 0xc88980..0xc88b30
    bool IsOpen() const { return open; }
    bool TutorialOpen() const { return open && useTutorial; }
    bool RequestsPause() const { return open && pause; }
    bool Initialized() const { return initialized; }
    unsigned Step() const { return step; }
    float Remaining() const { return remaining; }
};
} // namespace Moho

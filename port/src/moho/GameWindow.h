#pragma once
#include "AppWindow.h"
#include "WindowHost.h"
#include <array>
#include <functional>

namespace Moho {
class CUserPrefs;
class MainMenu;
struct GameDisplayHost;

// The platform owns the window, client and display. Frame messages keep
// the menu and preference services borrowed for the frame lifetime.
struct GameWindowHost {
    using Handle=std::uintptr_t;
    WindowSize minimum{1024,768};
    std::function<Handle(const wchar_t*,WindowPoint,WindowSize,std::int32_t,const wchar_t*)> create;
    std::function<void(WindowSize)> minimumSize;
    std::function<void(const wchar_t*,int)> icon;
    std::function<void()> destroy,exitLoop;
    std::function<void(bool)> maximize;
    std::function<bool()> minimized;
    std::function<WindowPoint()> position;
    MainMenu* menu=nullptr;
    CUserPrefs* prefs=nullptr;
    bool configuring=false;                                                    // 0x18cad4e
    // LoadingScreen::Visible, the HUD block flag and MoviePlayback::Active.
    std::function<bool()> loading,blocked,moviePlaying;                         // 0x18f40c9, 0x18f3b25, 0x18f7296
    GameDisplayHost* display=nullptr;
};

class WSupComFrame final : public AppWindow {
    GameWindowHost& host;
    std::uintptr_t handle=0;
    void SaveSize();
public:
    WSupComFrame(GameWindowHost&,const char*,WindowPoint,WindowSize,std::int32_t); // 0xc99830
    ~WSupComFrame() override;                                                  // 0xc999f0, 0xc9a140
    WSupComFrame(const WSupComFrame&)=delete;
    WSupComFrame& operator=(const WSupComFrame&)=delete;
    std::uintptr_t WindowHandle() const override { return handle; }
    bool resizing=false,maximized=false,active=false;
    void Maximize(bool);                                                       // 0xc99a30
    void OnClose();                                                            // 0xc99a50
    void OnMove();                                                             // 0xc99b90
    void Resize();                                                             // 0xc99cc0
    std::intptr_t DefaultProcess(unsigned,std::uintptr_t,std::intptr_t);       // 0xc99dc0
    std::intptr_t Process(unsigned,std::uintptr_t,std::intptr_t);              // 0xc99e30

    enum class Event { Close,Move };
    struct Binding {
        Event event;
        void (WSupComFrame::*handler)();
    };
    static const std::array<Binding,2>& Events();                              // 0xc9a1a0
    void Dispatch(Event);
};
} // namespace Moho

#pragma once
#include "GameWindows.h"
#include "GameDisplaySettings.h"

namespace Moho {
// The game windows, user state and renderer stay with the launcher. Creating
// a device publishes the active context through the primary display host.
struct GameDisplaySetup {
    using Context=GameDisplayHost::Context;
    explicit GameDisplaySetup(GameWindowsHost& services,GameWindows* owner=nullptr)
        :host(services),windows(owner) {}
    GameWindowsHost& host;
    GameWindows* windows;
    bool allowAdapterOptions=true;                                             // 0x151dc44
    std::function<std::string(const char*)> text;
    std::function<gpg::Rect2i(WindowPoint)> nearestMonitor;
    std::function<bool(const std::string&,bool,WindowPoint,Context&)> create;
    std::function<void(bool windowed)> registerOptions;
    std::function<void()> initializeMovies;
    GameDisplaySettings settings;
    bool Initialize(const CommandLine&);                                       // 0xc9ce40
private:
    int Integer(const char*) const;
    std::string Text(const char*) const;
    int Preference(const char*,int) const;
    void Restore(Context&) const;
    WindowPoint Position(const CommandLine&) const;
};
} // namespace Moho

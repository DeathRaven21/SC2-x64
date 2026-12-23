#pragma once
#include "Console.h"
#include "GameDisplaySetup.h"
#include <array>

namespace Moho {
// Borrow the same display services as startup, including the active profile,
// renderer, user VM and both frames' configuration guards.
class GameDisplayCommands {
public:
    GameDisplayCommands(Console&,GameDisplaySetup&);
    WSupComFrame* frame=nullptr;
    std::function<void(unsigned)> setStyle;
    std::function<void()> removeTopmost;
    std::function<void(WindowRect,unsigned)> resizeFrame;
    std::function<void(bool)> refresh;
    std::array<float,3> cameraScale{{1.2f,1.f,.9f}};                            // 0x15277e8..0x15277e0

    void Primary(const ConsoleArgs&);                                           // 0xca16a0
    void Secondary(const ConsoleArgs&);                                         // 0xca19b0
    void AntiAliasing(const ConsoleArgs&);                                      // 0xca1a00
    void ScaleLOD(const ConsoleArgs&);                                          // 0xca1a60
    void VerticalSync(const ConsoleArgs&);                                      // 0xca1dc0
    void ToggleCursorClip(const ConsoleArgs&);                                  // 0xca22d0
private:
    Console& console;
    GameDisplaySetup& setup;
    CConFunc primary,secondary,antialias,lod,sync,clip;
    void Execute(const std::string&);
};
} // namespace Moho

#pragma once
#include "ConsoleVariables.h"
#include "FrameDump.h"
#include "GameTime.h"
#include <optional>
#include <utility>

namespace Moho {
struct SimConsoleContext;
namespace draw {
struct FrameDumpServices {
    std::function<std::string()> profile;
    std::function<std::optional<std::string>(const std::wstring&)> picker;
    std::function<std::string(lua_State*)> screenshots;
    const GameDateTime::Source* clock=nullptr;
};

class FrameDumpConsole {
public:
    FrameDumpConsole(Console& registry,SimConsoleContext& ui,FrameDumpServices services={});
    static FrameDumpConsole& Get();
    void SetScreenshots(std::function<std::string(lua_State*)> path) {
        services.screenshots=std::move(path);
    }
private:
    void Timestamp();                                                         // 0x9fd230
    bool ChooseDirectory();                                                    // 0x9fd2d0
    void Toggle();                                                            // 0x9fd5c0
    void Single(const ConsoleArgs&);                                          // 0x9fd620

    SimConsoleContext& ui;
    FrameDumpServices services;
    FrameDump& state=FrameDump::Get();
    TConVar<int> outputFrameNumber;
    TConVar<float> rate;
    CConFunc frames,frame;
};
} // namespace draw
} // namespace Moho

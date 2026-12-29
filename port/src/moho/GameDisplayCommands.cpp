#include "GameDisplayCommands.h"
#include "Resolution.h"
#include "UserPrefs.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
namespace {
struct Configuring {
    GameWindowsHost& host;
    explicit Configuring(GameWindowsHost& h):host(h) {
        host.primary.configuring=host.secondary.configuring=true;
    }
    ~Configuring() { host.primary.configuring=host.secondary.configuring=false; }
};
void Reset(GameDisplayHost& display,const GameDisplayHost::Context& mode) {
    if (display.blank) display.blank();
    if (display.reset) display.reset(mode);
}
} // namespace

GameDisplayCommands::GameDisplayCommands(Console& c,GameDisplaySetup& s)
    :console(c),setup(s),
     primary(c,"SC_PrimaryAdapter","",[this](const auto& a) { Primary(a); }),
     secondary(c,"SC_SecondaryAdapter","",[this](const auto& a) { Secondary(a); }),
     antialias(c,"SC_AntiAliasingSamples","",[this](const auto& a) { AntiAliasing(a); }),
     lod(c,"SC_CameraScaleLOD","",[this](const auto& a) { ScaleLOD(a); }),
     sync(c,"SC_VerticalSync","",[this](const auto& a) { VerticalSync(a); }),
     clip(c,"SC_ToggleCursorClip","Set the cursor clip to either the pre-launch clip or the current clip",
          [this](const auto& a) { ToggleCursorClip(a); }) {}

void GameDisplayCommands::Primary(const ConsoleArgs& args) {
    auto& window=setup.host.primary;
    auto* display=window.display;
    if (!display || !display->context) return;
    auto mode=display->context();
    Configuring guard(setup.host);
    if (args.size()!=2 || args[1]=="overridden" || mode.heads.empty()) return;
    auto& head=mode.heads.front();
    head.fullscreen=args[1]!="windowed";
    if (head.fullscreen) {
        if (setStyle) setStyle(0x200800);
        if (frame) frame->Maximize(false);
        else if (window.maximize) window.maximize(false);
        head.mode=Resolution(args[1]).mode;
    } else {
        if (setStyle) setStyle(0x20400e40);
        auto size=window.minimum;
        if (window.prefs) {
            size.width=window.prefs->ReadInt("Windows.Main.Previous.width",size.width);
            size.height=window.prefs->ReadInt("Windows.Main.Previous.height",size.height);
        }
        head.mode={unsigned(size.width),unsigned(size.height),0};
        if (removeTopmost) removeTopmost();
    }
    if (resizeFrame) resizeFrame({-1,-1,-1,-1},3);
    if (refresh) refresh(true);
    Reset(*display,mode);
    int width=int(head.mode.width),height=int(head.mode.height);
    if (display->setClientSize) display->setClientSize({width,height});
    if (display->resizeClient) display->resizeClient({-1,-1,width,height},0);
    display->UpdateCursor(mode);
}

void GameDisplayCommands::Secondary(const ConsoleArgs& args) {
    auto* display=setup.host.primary.display;
    if (args.size()==2 && display)
        setup.settings.RegisterSecondary(*display,args[1]=="true",setup.allowAdapterOptions);
}

void GameDisplayCommands::Execute(const std::string& text) {
    auto* display=setup.host.primary.display;
    if (display && display->execute) display->execute(text.c_str());
    else console.Execute(text.c_str());
}

void GameDisplayCommands::AntiAliasing(const ConsoleArgs& args) {
    if (args.size()!=2) return;
    auto* display=setup.host.primary.display;
    if (!display || display->execute || !display->context || !display->reset) {
        Execute(gpg::STR_Printf("d3d_AntiAliasingSamples %s",args[1].c_str()));
        return;
    }
    // The window can own the renderer without a CD3DDevice client. Use
    // its pending mode so a single Apply keeps resolution, AA and VSync.
    auto mode=display->context();
    if (mode.heads.empty()) return;
    Configuring guard(setup.host);
    auto packed=unsigned(std::atoi(args[1].c_str()));
    for (auto& head:mode.heads) {
        head.sampleType=packed>>5;
        head.sampleQuality=packed&31;
    }
    Reset(*display,mode);
}

void GameDisplayCommands::ScaleLOD(const ConsoleArgs& args) {
    if (args.size()!=2) return;
    auto index=unsigned(std::atoi(args[1].c_str()));
    if (index>=cameraScale.size()) return;
    auto value=gpg::STR_Printf("%g",double(cameraScale[index]));
    for (auto* prefix:{"cam_DefaultLOD ","cam_SetLOD WorldCamera ",
                       "cam_SetLOD WorldCamera2 ","cam_SetLOD CameraHead2 "})
        Execute(prefix+value);
}

void GameDisplayCommands::VerticalSync(const ConsoleArgs& args) {
    auto* display=setup.host.primary.display;
    if (!display || !display->context) return;
    auto mode=display->context();
    Configuring guard(setup.host);
    if (args.size()!=2) return;
    mode.vsync=std::atoi(args[1].c_str())==1;
    Reset(*display,mode);
}

void GameDisplayCommands::ToggleCursorClip(const ConsoleArgs& args) {
    auto* display=setup.host.primary.display;
    if (!display || !display->clip || args.size()!=2) return;
    if (args[1]=="0") {
        display->clip(nullptr);
    } else if (display->context && display->bounds) {
        const auto& heads=display->context().heads;
        if (heads.size()==1 && heads.front().fullscreen) {
            auto window=reinterpret_cast<std::uintptr_t>(heads.front().focusWindow);
            auto bounds=display->bounds(window);
            display->clip(&bounds);
        }
    }
}
} // namespace Moho

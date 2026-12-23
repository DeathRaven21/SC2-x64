#pragma once
#include "GameWindow.h"
#include "GameDisplay.h"
#include <memory>

namespace Moho {
class CommandLine;
class CScApp;
struct D3DWindowHost;
struct RenderViewportHost;
class WRenViewport;

struct GameWindowsHost {
    GameWindowHost primary,secondary;
    AppWindowServices* windows=nullptr;
    WindowHost* parent=nullptr;
    RenderViewportHost* renderer=nullptr;
    std::function<std::unique_ptr<D3DWindowHost>()> child;
    std::function<void(WSupComFrame&,bool)> show;
    std::function<void()> dismissSplash;
    std::function<bool(GameDisplayHost::Context&)> createDevice;
    std::function<void(WRenViewport&)> initialize,focus;
    std::function<void()> ensureLog;
    // The primary input target uses the render child. The secondary frame
    // receives input directly, indicated by a null child.
    std::function<void(WSupComFrame&,WRenViewport*)> input;
    std::function<bool()> processIdle;
};

// Keep both the launcher and the platform adapters alive while the pair
// of frames owns the render child. Device shutdown precedes frame release.
class GameWindows {
public:
    GameWindows(CScApp&,GameWindowsHost&);
    ~GameWindows();
    GameWindows(const GameWindows&)=delete;
    GameWindows& operator=(const GameWindows&)=delete;
    bool Create(const CommandLine&,const std::string& title,bool maximize,
                WindowPoint,GameDisplayHost::Context&);                         // 0xc9c320
    void Destroy();
    void Shutdown();                                                          // 0xc9db81
    WRenViewport* View() const { return view.get(); }
private:
    CScApp& app;
    GameWindowsHost& host;
    std::unique_ptr<WSupComFrame> primary,secondary;
    std::unique_ptr<WRenViewport> view;
    void Show(WSupComFrame&,bool);
    void ReleasePrimary();
    void ReleaseSecondary();
    WindowSize ClientSize(WindowSize) const;
    bool Failed();
};
} // namespace Moho

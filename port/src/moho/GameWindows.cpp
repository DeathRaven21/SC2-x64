#include "GameWindows.h"
#include "CommandLine.h"
#include "GameApplication.h"
#include "GameWindowPaint.h"
#include "RenderViewport.h"

namespace Moho {
GameWindows::GameWindows(CScApp& owner,GameWindowsHost& h):app(owner),host(h) {}
GameWindows::~GameWindows() { Destroy(); }

void GameWindows::Destroy() {
    view.reset();
    ReleaseSecondary();
    ReleasePrimary();
}

void GameWindows::Shutdown() {
    view.reset();
    ReleasePrimary();
    ReleaseSecondary();
}

void GameWindows::ReleaseSecondary() {
    if (app.secondaryWindow==secondary.get()) app.secondaryWindow=nullptr;
    secondary.reset();
}

void GameWindows::ReleasePrimary() {
    if (!primary) return;
    if (app.mainWindow==primary.get()) app.mainWindow=nullptr;
    if (host.windows && host.windows->MainWindow()==primary.get())
        host.windows->SetMainWindow(nullptr);
    auto* display=host.primary.display;
    if (display && display->mainWindow==primary.get()) display->mainWindow=nullptr;
    primary.reset();
}

void GameWindows::Show(WSupComFrame& frame,bool visible) {
    if (host.show) host.show(frame,visible);
}

WindowSize GameWindows::ClientSize(WindowSize requested) const {
    auto* display=host.primary.display;
    return display && display->clientSize?display->clientSize():requested;
}

bool GameWindows::Failed() {
    Destroy();
    if (host.processIdle) while (host.processIdle()) {}
    return false;
}

bool GameWindows::Create(const CommandLine& command,const std::string& title,bool maximize,
                         WindowPoint position,GameDisplayHost::Context& config) {
    if (config.heads.empty() || !host.renderer || !host.child) return false;
    Destroy();
    auto& main=config.heads.front();
    const int style=main.fullscreen?0x00200800:0x20400e40;
    WindowSize size{int(main.mode.width),int(main.mode.height)};
    primary=std::make_unique<WSupComFrame>(host.primary,title.c_str(),position,size,style);
    app.mainWindow=primary.get();
    auto* display=host.primary.display;
    auto adoptSize=[&] {
        size=ClientSize(size);
        main.mode.width=unsigned(size.width);
        main.mode.height=unsigned(size.height);
    };
    bool dismissed=false;
    auto dismiss=[&] {
        if (!dismissed && host.dismissSplash) host.dismissSplash();
        dismissed=true;
    };
    if (!main.fullscreen) {
        if (maximize) primary->Maximize(true);
        else {
            if (display && display->setClientSize) display->setClientSize(size);
            adoptSize();
        }
        if (!command.Find("/splash")) dismiss();
    }
    Show(*primary,!main.fullscreen);
    if (!main.fullscreen && maximize) adoptSize();
    if (host.windows) host.windows->SetMainWindow(primary.get());
    if (display) display->mainWindow=primary.get();
    auto clientSize=ClientSize(size);
    auto child=host.child();
    if (!child) { dismiss();return Failed(); }
    bool dual=config.heads.size()>1;
    view=WRenViewport::Create(std::move(child),host.parent,title.c_str(),clientSize,dual,*host.renderer);
    main.focusWindow=reinterpret_cast<void*>(primary->WindowHandle());
    main.deviceWindow=view->mWindow->GetHandle();
    if (dual) {
        auto& other=config.heads[1];
        WindowSize second{int(other.mode.width),int(other.mode.height)};
        secondary=std::make_unique<WSupComFrame>(host.secondary,title.c_str(),position,second,style);
        app.secondaryWindow=secondary.get();
        Show(*secondary,!other.fullscreen);
        other.focusWindow=main.focusWindow;
        other.deviceWindow=reinterpret_cast<void*>(secondary->WindowHandle());
    }

    // The initial paint has event id zero and precedes device creation.
    view->OnPaint(GamePaintEvent(0));
    if (display && display->blankFrames) display->blankFrames(true);
    config.option08=!command.Find("/novalidate");
    if (!host.createDevice || !host.createDevice(config)) {
        dismiss();
        return Failed();
    }
    if (host.initialize) host.initialize(*view);
    if (display && display->blankFrames) display->blankFrames(false);
    dismiss();
    Show(*primary,true);
    if (secondary) Show(*secondary,true);
    WRenViewport::Set(view.get());
    if (host.focus) host.focus(*view);
    if (host.ensureLog) host.ensureLog();
    if (host.input) {
        host.input(*primary,view.get());
        if (secondary) host.input(*secondary,nullptr);
    }
    return true;
}
} // namespace Moho

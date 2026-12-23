#include "GameWindow.h"
#include "GameDisplay.h"
#include "UserPrefs.h"
#include <algorithm>

namespace Moho {
namespace {
// Keep message values independent of the native platform headers.
constexpr unsigned sizeMessage=0x05,activateApp=0x1c,systemCommand=0x112,exitSizeMove=0x232;
constexpr std::uintptr_t resizeCommand=0xf000,keyMenu=0xf100;
constexpr std::uintptr_t sizeRestored=0,sizeMaximized=2;
} // namespace

void WSupComFrame::Resize() {
    auto* display=host.display;
    if (!display || !display->clientSize || !display->resizeClient || !display->context) return;
    auto size=display->clientSize();
    size.width=std::max(size.width,host.minimum.width);
    size.height=std::max(size.height,host.minimum.height);
    if (display->setClientSize) display->setClientSize(size);
    display->resizeClient({-1,-1,size.width,size.height},0);
    auto mode=display->context();
    if (mode.heads.empty()) return;
    mode.heads[0].mode.width=unsigned(size.width);
    mode.heads[0].mode.height=unsigned(size.height);
    if (display->ready && display->ready()) {
        if (display->blank) display->blank();
        if (display->reset) display->reset(mode);
    }
}

std::intptr_t WSupComFrame::DefaultProcess(unsigned message,std::uintptr_t w,std::intptr_t l) {
    auto* display=host.display;
    if (message==systemCommand) {
        if ((w&~std::uintptr_t(15))==resizeCommand) {
            resizing=true;
            if (display && display->blankFrames) display->blankFrames(true);
        }
        if (w==keyMenu && !l) return 0;
    }
    return display && display->defaultProcess?display->defaultProcess(message,w,l):0;
}

void WSupComFrame::SaveSize() {
    if (!host.prefs || !host.display || !host.display->clientSize) return;
    auto size=host.display->clientSize();
    host.prefs->WriteInt("Windows.Main.width",size.width);
    host.prefs->WriteInt("Windows.Main.height",size.height);
}

std::intptr_t WSupComFrame::Process(unsigned message,std::uintptr_t w,std::intptr_t l) {
    auto* display=host.display;
    if (!display) return 0;
    if (!host.configuring && display->resizeClient && display->context) {
        display->context();
        if (resizing && message==exitSizeMove) {
            Resize();
            SaveSize();
            if (display->blankFrames) display->blankFrames(false);
            resizing=false;
        } else if (message==sizeMessage && w==sizeMaximized) {
            Resize();
            if (host.prefs) host.prefs->WriteBool("Windows.Main.maximized",true);
            maximized=true;
        }
        if (!resizing && message==sizeMessage && w==sizeRestored && maximized) {
            Resize();
            SaveSize();
            if (host.prefs) host.prefs->WriteBool("Windows.Main.maximized",false);
            maximized=false;
        }
    }
    if (message==activateApp) {
        active=w!=0;
        if (active) display->UpdateCursor();
        else if (display->clip) display->clip(nullptr);
    } else if (message==systemCommand) {
        if (w==1 || w==2) {
            if (display->execute) display->execute(w==1?"WIN_ToggleLogDialog":"SC_LuaDebugger");
        } else if (w==keyMenu && display->context) {
            const auto& heads=display->context().heads;
            if (!heads.empty() && heads[0].fullscreen) return 0;
        }
    }
    return display->process?display->process(message,w,l):0;
}
} // namespace Moho

#pragma once
#include "AppWindow.h"
#include "WindowHost.h"
#include "gpg/Display.h"
#include "gpg/Rect.h"
#include <functional>

struct lua_State;
namespace gpg::gal { class Renderer; }
namespace Moho {
class CD3DDevice;

// Resize and activation dispatch through services supplied by the owner.
// No window handles, user options or renderer singleton are looked up here.
struct GameDisplayHost {
    using Context=gpg::gal::DeviceContext;
    using Handler=std::function<std::intptr_t(unsigned,std::uintptr_t,std::intptr_t)>;
    Handler process,defaultProcess;
    std::function<void(const char*)> execute;
    std::function<WindowSize()> clientSize;
    std::function<void(WindowSize)> setClientSize;
    std::function<void(WindowRect,unsigned)> resizeClient;                      // 0x18ca588
    std::function<const Context&()> context;                                  // 0x18f3238
    std::function<bool()> ready;
    std::function<void()> blank;
    std::function<void(bool)> blankFrames;
    std::function<void(const Context&)> reset;

    lua_State* user=nullptr;
    std::function<int(const char*)> option;
    const AppWindow* mainWindow=nullptr;
    std::function<gpg::Rect2i(std::uintptr_t)> bounds;
    std::function<void(const gpg::Rect2i*)> clip;

    void Attach(gpg::gal::Renderer&,CD3DDevice&);
    void UpdateCursor() const;                                                 // 0xc9ea20
    void UpdateCursor(const Context&) const;                                  // 0xca1918
};
} // namespace Moho

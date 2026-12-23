#include "GameDisplay.h"
#include "D3DDevice.h"
#include "UserOptions.h"

namespace Moho {
void GameDisplayHost::Attach(gpg::gal::Renderer& renderer,CD3DDevice& device) {
    context=[&renderer]() -> const Context& { return renderer.GetContext(); };
    ready=[&renderer] { return renderer.Test()==gpg::gal::DeviceStatus::Ready; };
    blank=[&device] { device.BlankFrame(); };
    blankFrames=[&device](bool value) { device.SetBlankFrame(value); };
    reset=[&device](const Context& next) { device.Reset(next); };
}

void GameDisplayHost::UpdateCursor() const {
    if (!context) return;
    auto mode=context();
    UpdateCursor(mode);
}

void GameDisplayHost::UpdateCursor(const Context& mode) const {
    if (mode.heads.empty()) return;
    if (mode.heads.size()==1 && mode.heads[0].fullscreen) {
        constexpr auto key="lock_fullscreen_cursor_to_window";
        int lock=option?option(key):(user?GetUserOptionInteger(user,key):0);
        if (lock==1 && mainWindow && bounds) {
            auto rect=bounds(mainWindow->WindowHandle());
            if (clip) clip(&rect);
            return;
        }
    }
    if (clip) clip(nullptr);
}
} // namespace Moho

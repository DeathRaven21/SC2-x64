#include "RenderViewport.h"
#include "SceneRender.h"
#include "gpg/GraphicsDevice.h"

namespace Moho {
const WRenViewport::MouseTable& WRenViewport::GetMouseEventTable() {
    static const MouseTable table{WD3DViewport::GetEventTable(),
        {{-1,-1,MouseEntry::EnterWindow},{-1,-1,MouseEntry::LeaveWindow}}};
    return table;
}

void WRenViewport::MouseEntry::Dispatch(HWND (WINAPI* focus)(HWND)) const {
    auto* device=gpg::gal::Device::GetInstance();
    if (!device || !draw::SceneRenderSettings::mouseAutoFocus) return;
    const auto& display=device->GetContext();
    unsigned index=event==EnterWindow?0:1;
    if (index<display.HeadCount())
        focus(static_cast<HWND>(display.GetHead(index).deviceWindow));
}
} // namespace Moho
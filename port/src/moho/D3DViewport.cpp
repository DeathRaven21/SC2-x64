#include "D3DViewport.h"
#include "D3DDevice.h"
#include "QuadBuffers.h"
#include "WorldParticles.h"
#include "gpg/Str.h"

namespace Moho {

void D3DWindowHost::Invalidate(HWND handle, const RECT* rect, bool erase) {
    ::InvalidateRect(handle,rect,erase);
}
void D3DWindowHost::ClearWindowCursor() { ::SetCursor(nullptr); }

WD3DViewport::WD3DViewport(std::unique_ptr<D3DWindowHost> window, WindowHost* parent,
                           const char* name, WindowSize size)                    // 0x433a90
    : mWindow(std::move(window)) {
    mWindow->Create(parent,-1,{},size,0,gpg::STR_Utf8ToWide(name).c_str());
}
const WD3DViewport::EventEntry* WD3DViewport::GetEventTable() {
    static constexpr EventEntry entries[]{                                      // 0x15279c8
        {-1,-1,Paint}, {-1,-1,EraseBackground}
    };
    return entries;
}
void WD3DViewport::Refresh(bool erase, const WindowRect* rect) {
    HWND handle = mWindow->GetHandle();
    if (!handle) return;
    if (!rect) {
        mWindow->Invalidate(handle,nullptr,erase);
        return;
    }
    // Match x86 ADD on signed coordinates, including wrapping endpoints.
    RECT bounds{rect->x,rect->y,LONG(uint32_t(rect->x)+rect->width),LONG(uint32_t(rect->y)+rect->height)};
    mWindow->Invalidate(handle,&bounds,erase);
}
void WD3DViewport::PaintBlack(D3DPaintContext& dc) {                             // 0x433b70
    dc.SetBrush(D3DPaintContext::Black);
    auto size = dc.GetSize();
    dc.DrawRectangle(0,0,size.width,size.height);
    dc.SetBrush(D3DPaintContext::Null);
}
void WD3DViewport::OnPaint() {
    auto dc = mWindow->BeginPaint();
    auto& device = CD3DDevice::Get();
    if (gpg::gal::Device::GetInstance()) {
        mAttachment.reset();
        device.RenderFrame();
    } else {
        PaintBlack(*dc);
    }
}
void WD3DViewport::OnEraseBackground(D3DPaintContext& dc) {
    if (CD3DDevice::Get().mPaintBackground) PaintBlack(dc);
}
std::intptr_t WD3DViewport::WindowProc(unsigned message, std::uintptr_t wParam,
                                      std::intptr_t lParam) {                     // 0x433ca0
    auto& device = CD3DDevice::Get();
    if (message == WM_SETCURSOR && uint16_t(lParam) == HTCLIENT) {
        const bool hasCursor = bool(device.mCursor.texture);
        if (device.windowsCursor ? hasCursor : (hasCursor || !device.mCursorVisible)) {
            if (device.windowsCursor) device.ApplyCursor();
            else mWindow->ClearWindowCursor();
            device.ShowCursor(device.mCursorVisible);
            return 1;
        }
    }
    return mWindow->WindowProc(message,wParam,lParam);
}

void ShutdownGraphics() {
    QuadBuffers::Get().ResetIndices();
    PARTICLES_Shutdown();
    auto& device=CD3DDevice::Get();
    if (device.GetRenderer() && device.GetClient() && device.GetResources()) device.Shutdown();
}

void ShutdownGraphics(std::unique_ptr<ID3DIndexSheet>& secondary, void (*shutdownCache)()) {
    QuadBuffers::Get().ResetIndices();                                            // 0x18ccb04
    shutdownCache();
    secondary.reset();                                                          // 0x18cd428
    CD3DDevice::Get().Shutdown();
}

} // namespace Moho

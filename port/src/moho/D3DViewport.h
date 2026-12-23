#pragma once
#include "D3DDeviceHost.h"
#include "WindowHost.h"
#include <windows.h>
#include <memory>

namespace Moho {

class PrimitiveBatch;
struct GamePaintEvent;

// wxPaintDC and wxEraseEvent supply the same drawing operations.
struct D3DPaintContext {
    enum Brush { Black, Null };
    virtual ~D3DPaintContext() = default;
    virtual void SetBrush(Brush) = 0;
    virtual WindowSize GetSize() const = 0;
    virtual void DrawRectangle(int x, int y, int width, int height) = 0;
};
struct D3DWindowHost : WindowHost {
    virtual std::unique_ptr<D3DPaintContext> BeginPaint() = 0;                    // 0xcdd580, 0xcdd670
    virtual HWND GetHandle() const = 0;
    virtual void Invalidate(HWND, const RECT*, bool erase);
    virtual void ClearWindowCursor();
    virtual std::intptr_t WindowProc(unsigned message, std::uintptr_t wParam,
                                     std::intptr_t lParam) = 0;                  // 0xcd5af0
};

class WD3DViewport : public ID3DDeviceClient {
public:
    struct Attachment { virtual ~Attachment() = default; };
    enum Event { Paint, EraseBackground };
    struct EventEntry { int first, last; Event event; };
    WD3DViewport(std::unique_ptr<D3DWindowHost>, WindowHost* parent, const char* name, WindowSize);
    ~WD3DViewport() override = default;                                                    // 0x42fbd0
    WD3DViewport(const WD3DViewport&) = delete;
    WD3DViewport& operator=(const WD3DViewport&) = delete;
    static const EventEntry* GetEventTable();                                   // 0x433a80
    void OnPaint();                                                            // 0x433bd0
    void OnPaint(const GamePaintEvent&) { OnPaint(); }
    void OnEraseBackground(D3DPaintContext&);                                   // 0x433c80
    std::intptr_t WindowProc(unsigned message, std::uintptr_t wParam, std::intptr_t lParam);
    void Refresh(bool erase, const WindowRect* rect) override;                    // 0xcd1510
    void OnDeviceCreated(bool) override {}                                       // 0x42fc30
    void Render() override {}                                                    // 0x42fc40
    virtual void Slot214() {}                                                    // 0x42fc50
    void OnDeviceLost(bool) override {}                                          // 0x42fc60
    virtual PrimitiveBatch* GetPrimitiveBatch() const { return nullptr; }        // 0x42fc70

    std::unique_ptr<D3DWindowHost> mWindow;
    std::unique_ptr<Attachment> mAttachment;                                    // +0x124
private:
    static void PaintBlack(D3DPaintContext&);
};

// 0x433a30 releases the two global quad index sheets on either side of
// the render cache shutdown (0x4bf610), then shuts down the game device.
void ShutdownGraphics();
void ShutdownGraphics(std::unique_ptr<ID3DIndexSheet>& secondary, void (*shutdownCache)());

} // namespace Moho

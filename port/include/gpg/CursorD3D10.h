#pragma once
#include "Texture.h"
#include <windows.h>

namespace gpg::gal {

struct CursorCalls {
    decltype(&::SetCursor) setCursor = ::SetCursor;
    decltype(&::DestroyIcon) destroyIcon = ::DestroyIcon;
    decltype(&::ShowCursor) showCursor = ::ShowCursor;
    decltype(&::GetDC) getDC = ::GetDC;
    decltype(&::ReleaseDC) releaseDC = ::ReleaseDC;
    decltype(&::CreateDIBSection) createDIBSection = ::CreateDIBSection;
    decltype(&::CreateBitmap) createBitmap = ::CreateBitmap;
    decltype(&::CreateIconIndirect) createIconIndirect = ::CreateIconIndirect;
    decltype(&::DeleteObject) deleteObject = ::DeleteObject;
};

class CursorD3D10 {
    CursorCalls api_;
    HCURSOR previous_ = nullptr;
    HCURSOR cursor_ = nullptr;
    HCURSOR Create(CursorContext::Point, std::shared_ptr<Texture>);
public:
    explicit CursorD3D10(CursorCalls api = {}) : api_(api) {} // 0xbaf5f0
    CursorD3D10(const CursorD3D10&) = delete;
    CursorD3D10& operator=(const CursorD3D10&) = delete;
    virtual ~CursorD3D10() { Reset(); } // 0xbaf600, 0xbaf660
    void Set(const CursorContext&);
    void Apply() const { api_.setCursor(cursor_); } // 0xbaf730, 0xbb1f00
    void Show(bool visible) const;
    void Reset();
};

} // namespace gpg::gal

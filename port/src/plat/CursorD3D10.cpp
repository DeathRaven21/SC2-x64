#include "gpg/CursorD3D10.h"

namespace gpg::gal {

void CursorD3D10::Reset() { // 0xbaf700
    api_.setCursor(previous_);
    if (cursor_) api_.destroyIcon(cursor_);
    previous_ = cursor_ = nullptr;
}

void CursorD3D10::Set(const CursorContext& c) { // 0xbaf690, 0xbb1ee0
    Reset();
    cursor_ = Create(c.hotspot,c.texture);
    previous_ = api_.setCursor(cursor_);
}

void CursorD3D10::Show(bool visible) const { // 0xbaf740, 0xbb1f10
    if (visible) {
        while (api_.showCursor(TRUE) < 0) {}
    } else {
        while (api_.showCursor(FALSE) >= 0) {}
    }
}

HCURSOR CursorD3D10::Create(CursorContext::Point p, std::shared_ptr<Texture> texture) { // 0xbaf770
    if (!texture) return nullptr;
    constexpr int size = 32;
    BITMAPV5HEADER header{};
    header.bV5Size = sizeof header;
    header.bV5Width = header.bV5Height = size;
    header.bV5Planes = 1;
    header.bV5BitCount = 32;
    header.bV5Compression = BI_BITFIELDS;
    header.bV5RedMask = 0x00ff0000;
    header.bV5GreenMask = 0x0000ff00;
    header.bV5BlueMask = 0x000000ff;
    header.bV5AlphaMask = 0xff000000;
    HDC dc = api_.getDC(nullptr);
    void* bits = nullptr;
    HBITMAP color = api_.createDIBSection(dc,reinterpret_cast<BITMAPINFO*>(&header),
                                         DIB_RGB_COLORS,&bits,nullptr,0);
    api_.releaseDC(nullptr,dc);
    if (!bits || !color) {
        if (color) api_.deleteObject(color);
        return nullptr;
    }

    auto lock = texture->Lock(0,{},TextureLock::Read);
    const size_t stride = lock.pitch & ~3u;
    bool valid = lock.pixels && stride >= size*4;
    if (valid) {
        // Positive DIB height means bottom-up rows. Convert RGBA to BGRA.
        const auto* in = static_cast<const unsigned char*>(lock.pixels);
        auto* out = static_cast<unsigned char*>(bits);
        for (int y=0; y<size; ++y) {
            const auto* row = in+(size-1-y)*stride;
            for (int x=0; x<size; ++x) {
                *out++ = row[x*4+2];
                *out++ = row[x*4+1];
                *out++ = row[x*4];
                *out++ = row[x*4+3];
            }
        }
    }
    texture->Unlock(lock);
    HCURSOR result = nullptr;
    HBITMAP mask = valid ? api_.createBitmap(size,size,1,1,nullptr) : nullptr;
    if (mask) {
        ICONINFO info{FALSE,DWORD(p.x),DWORD(p.y),mask,color};
        result = api_.createIconIndirect(&info);
    }
    api_.deleteObject(color);
    if (mask) api_.deleteObject(mask);
    return result;
}

} // namespace gpg::gal

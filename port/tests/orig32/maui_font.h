#pragma once
#include "maui_control.h"

namespace maui32 {
// The original deletes two selected objects, then deletes the DC with
// DeleteObject. Capture its order, then release the real handles safely.
inline BOOL WINAPI Cleanup(HGDIOBJ obj) {
    static unsigned phase = 0;
    static HGDIOBJ handles[2]{};
    if (phase < 2) {
        Check(GetObjectType(obj) == (phase ? OBJ_BITMAP : OBJ_FONT));
        handles[phase++] = obj;
    } else {
        Check(GetObjectType(obj) == OBJ_MEMDC);
        DeleteDC(static_cast<HDC>(obj));
        DeleteObject(handles[0]);
        DeleteObject(handles[1]);
        phase = 0;
    }
    return TRUE;
}

inline void PrepareFont() {
    SetImport(0x10c51e0, reinterpret_cast<void*>(CreateFontA));
    SetImport(0x10c51e4, reinterpret_cast<void*>(CreateCompatibleDC));
    SetImport(0x10c51e8, reinterpret_cast<void*>(CreateBitmap));
    SetImport(0x10c51ec, reinterpret_cast<void*>(SelectObject));
    SetImport(0x10c51f0, reinterpret_cast<void*>(GetTextMetricsW));
    SetImport(0x10c51f4, reinterpret_cast<void*>(GetKerningPairsW));
    SetImport(0x10c51f8, reinterpret_cast<void*>(Cleanup));
    SetImport(0x10c51fc, reinterpret_cast<void*>(SetTextAlign));
    SetImport(0x10c5200, reinterpret_cast<void*>(GetStockObject));
    SetImport(0x10c5204, reinterpret_cast<void*>(SetBkColor));
    SetImport(0x10c5208, reinterpret_cast<void*>(SetTextColor));
    SetImport(0x10c520c, reinterpret_cast<void*>(GetPixel));
    SetImport(0x10c58e4, reinterpret_cast<void*>(FillRect));
    SetImport(0x10c58e8, reinterpret_cast<void*>(DrawTextW));
    Call(0x1063860);
    Call(0x10638a0);
}
inline void FinishFont() { Call(0x1099760); }
} // namespace maui32

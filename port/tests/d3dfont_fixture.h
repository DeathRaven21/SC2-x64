#pragma once
#include "batchtex_fixture.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <array>

using namespace batchtest;
static unsigned made = 0, released = 0, draws = 0;
static HFONT WINAPI MakeFont(int h, int w, int escape, int angle, int weight, DWORD italic,
                            DWORD underline, DWORD strike, DWORD charset, DWORD out, DWORD clip,
                            DWORD quality, DWORD pitch, const char* name) {
    Check(!w && !escape && !angle && !weight && !italic && !underline && !strike &&
          charset == 1 && !out && !clip && quality == 4 && !pitch);
    std::printf("font(%d,%s) ", h, name);
    if (std::strcmp(name, "!failure") == 0) return nullptr;
    auto font = CreateFontA(h, w, escape, angle, weight, italic, underline, strike,
                            charset, out, clip, quality, pitch, name);
    Check(font != nullptr);
    ++made;
    return font;
}
static HDC WINAPI MemoryDC(HDC other) {
    Check(!other);
    HDC dc = CreateCompatibleDC(nullptr);
    Check(dc != nullptr);
    ++made;
    return dc;
}
static HBITMAP WINAPI Bitmap(int w, int h, UINT planes, UINT bits, const void* data) {
    Check(w == 128 && h == 128 && planes == 1 && bits == 32 && !data);
    auto bmp = CreateBitmap(w, h, planes, bits, data);
    Check(bmp != nullptr);
    ++made;
    return bmp;
}
static int WINAPI Draw(HDC dc, const wchar_t* text, int count, RECT* rect, UINT flags) {
    Check(count == 1 && (flags == 0xc20 || flags == 0x920));
    std::printf("g%u(%ld,%ld,%ld,%ld,%u) ", unsigned(*text),
                rect->left, rect->top, rect->right, rect->bottom, flags);
    ++draws;
    return DrawTextW(dc, text, count, rect, flags);
}
static BOOL WINAPI DropDC(HDC dc) {
    Check(DeleteDC(dc) != 0);
    ++released;
    return TRUE;
}
static BOOL WINAPI DropObject(HGDIOBJ obj) {
    Check(DeleteObject(obj) != 0);
    ++released;
    return TRUE;
}

struct Params {
    float position[3], x[3], y[3], limit;
    U color;
};
static void EmitTexture(U w, U h, const void* bytes, std::size_t n) {
    Check(n == w * h);
    std::printf("tex%u/%u ", w, h);
    Dump(bytes, n);
}

#pragma once
#include "maui_host.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace econfont {
using mauitest::Check;
inline int height=0;
inline wchar_t glyph=0;
inline std::string family;
inline HFONT WINAPI Font(int h,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,LPCSTR name) {
    height=-h;
    family=name;
    return reinterpret_cast<HFONT>(1);
}
inline HDC WINAPI Context(HDC source) { Check(!source);return reinterpret_cast<HDC>(std::uintptr_t(height+1024)); }
inline HBITMAP WINAPI Bitmap(int,int,UINT,UINT,const void*) { return reinterpret_cast<HBITMAP>(3); }
inline HGDIOBJ WINAPI Select(HDC,HGDIOBJ) { return nullptr; }
inline BOOL WINAPI Metrics(HDC dc,TEXTMETRICW* t) {
    *t={};
    int h=int(std::uintptr_t(dc))-1024;
    t->tmHeight=h+5;t->tmAscent=h;t->tmDescent=5;t->tmAveCharWidth=7;t->tmInternalLeading=2;
    return TRUE;
}
inline DWORD WINAPI Kerning(HDC,DWORD,KERNINGPAIR*) { return 0; }
inline BOOL WINAPI Discard(HGDIOBJ) { return TRUE; }
inline BOOL WINAPI ReleaseContext(HDC) { return TRUE; }
inline UINT WINAPI Align(HDC,UINT) { return 0; }
inline int WINAPI Draw(HDC dc,LPCWSTR s,int n,LPRECT box,UINT flags) {
    Check(n==1);glyph=*s;
    if (flags&DT_CALCRECT) { box->right=7+(*s&3)+int(std::uintptr_t(dc)&1);box->bottom=18; }
    return 18;
}
inline HGDIOBJ WINAPI Stock(int) { return reinterpret_cast<HGDIOBJ>(4); }
inline int WINAPI Fill(HDC,const RECT*,HBRUSH) { return 1; }
inline COLORREF WINAPI Color(HDC,COLORREF) { return 0; }
inline COLORREF WINAPI Pixel(HDC,int x,int y) {
    return x>7 && x<12 && y>4 && y<14 ? (x==9 && y==5 ? COLORREF(glyph)*0x10101u:0xffffffu):0; }
} // namespace econfont

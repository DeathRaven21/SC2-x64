#pragma once
#include "../include/gpg/CursorD3D10.h"
#include "float_fixture.h"

using namespace gpg::gal;
using U = uint32_t;
using gpg::Rect2i;
static U source[32*80], dib[32*32], rowPitch, iconId;
static int counter;
static void Check(bool b) { if (!b) std::abort(); }
template<class H> static H Handle(U n) {
    uintptr_t high = sizeof(void*)==8 ? uintptr_t(0x438000000000ULL) : 0;
    return reinterpret_cast<H>(n ? high | n : 0);
}
static U Id(HANDLE h) {
    U n=U(reinterpret_cast<uintptr_t>(h));
    Check(Handle<HANDLE>(n)==h);
    return n;
}
static HCURSOR active=Handle<HCURSOR>(8);
static HCURSOR WINAPI Set(HCURSOR h) {
    std::printf("S%x ",Id(h));
    HCURSOR old=active;
    active=h;
    return old;
}
static BOOL WINAPI Destroy(HICON h) {
    std::printf("D%x ",Id(h));
    return TRUE;
}
static int WINAPI Show(BOOL visible) {
    std::putchar(visible ? '+' : '-');
    counter += visible ? 1 : -1;
    Check(counter>=-32 && counter<=32);
    return counter;
}
static HDC WINAPI Acquire(HWND hwnd) {
    Check(!hwnd);
    std::putchar('G');
    return Handle<HDC>(1);
}
static int WINAPI Drop(HWND hwnd,HDC dc) {
    Check(!hwnd && Id(dc)==1);
    std::putchar('R');
    return TRUE;
}
static HBITMAP WINAPI MakeDib(HDC dc,const BITMAPINFO* h,UINT usage,void** bits,HANDLE section,DWORD off) {
    Check(Id(dc)==1 && usage==0 && !*bits && !section && !off && h->bmiHeader.biSize==sizeof(BITMAPV5HEADER));
    BITMAPV5HEADER header;
    std::memcpy(&header,h,sizeof header);
    floats::Print(header);
    *bits=dib;
    return Handle<HBITMAP>(2);
}
static HBITMAP WINAPI Mask(int w,int h,UINT planes,UINT bits,const void* data) {
    Check(w==32 && h==32 && planes==1 && bits==1 && !data);
    std::putchar('M');
    return Handle<HBITMAP>(3);
}
static HICON WINAPI MakeCursor(ICONINFO* info) {
    Check(!info->fIcon && Id(info->hbmColor)==2 && Id(info->hbmMask)==3);
    std::printf("I%lx,%lx ",info->xHotspot,info->yHotspot);
    floats::Print(dib);
    return Handle<HICON>(++iconId%7 ? iconId : 0);
}
static BOOL WINAPI Remove(HGDIOBJ h) {
    std::printf("X%u ",Id(h));
    return TRUE;
}
static TextureLock LockSource(U n,const Rect2i& area,U flags,U owners) {
    floats::Print(area);
    std::printf("L%u,%u,%u ",n,flags,owners);
    return {flags,n,rowPitch,source};
}
static bool UnlockSource(TextureLock lock) {
    Check(lock.pixels==source && lock.pitch==rowPitch);
    std::printf("U%u,%u ",lock.level,lock.flags);
    return true;
}

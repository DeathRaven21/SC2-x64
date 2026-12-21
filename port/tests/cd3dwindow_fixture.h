#pragma once
#include <cwchar>
#include <memory>
#include <string>

namespace device_test {
struct Dimensions { int width,height; };
static Dimensions area;
static const char* names[]{nullptr,"","view","Viewport 1","ViewPort alpha 2",
    "Upper \xce\x94","V\xef\xbc\x90\xef\xbc\x91","Moho \xe5\x8f\xb3\xe4\xb8\x8b"};
static void Created(bool parent,int id,int x,int y,int w,int h,int style,const wchar_t* name) {
    Trace('W',parent,id,x,y,w,h,style);
    while (*name) floats::Print(U(*name++));
}
static U Base(U message,U w,U l) {
    Trace('M',message,w,l);
    return (message+33*w)^l;
}
static void Brush(bool black) { Trace(black ? 'b':'n'); }
static void Rectangle(int x,int y,int w,int h) { Trace('R',x,y,w,h); }
static bool handle;
static void Invalidate(BOOL erase,const RECT* rect) {
    Trace('I',erase,bool(rect));
    if (rect) Trace('i',rect->left,rect->top,rect->right,rect->bottom);
}
static void ClearCache() { Trace('C'); }
} // namespace device_test

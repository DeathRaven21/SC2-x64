#include "cd3d_probe.h"
#include "../cd3dwindow_fixture.h"

namespace device_test {
struct Window {
    U* vt;
    U unused[72];
    U* attachment;
};
struct Wide { U proxy; wchar_t text[8]; U length,capacity; };
struct DC { U* vt; };
static Window view;
static U clientTable[0x21c/4],dcTable[0xec/4],attachmentTable[2],black;
static U* attachment=attachmentTable;
static U* client=clientTable;
static U& At(U a) { return *reinterpret_cast<U*>(a); }

static void* __cdecl Device() { return device; }
static void __thiscall WideText(const wchar_t** self,const wchar_t* name,U offset,int len) {
    static struct { int refs; U padding[2]; wchar_t text[128]; } buffer{-1,{},{}};
    Check(!offset && len==-101 && std::wcslen(name)<128);
    std::wcscpy(buffer.text,name);
    *self=buffer.text;
}
static void __thiscall MakeWindow(Window* self,void* parent,int id,int* pos,Dimensions* s,
                                   int style,const wchar_t** name) {
    Check(self==&view);
    Created(bool(parent),id,pos[0],pos[1],s->width,s->height,style,*name);
}
static void __thiscall DeleteWindow(Window* self) { Check(self==&view); Trace('d'); }
static void __thiscall DeleteAttachment(U** self,U flags) {
    Check(self==&attachment && flags==1);
    Trace('p');
}
static void __thiscall BeginPaint(DC* dc,Window* self) {
    Check(self==&view);
    dc->vt=dcTable;
    Trace('a');
}
static void __thiscall EndPaint(DC*) { Trace('e'); }
static void __thiscall SetBrush(DC*,U ptr) {
    Check(ptr==P(&black) || ptr==0x15782ac);
    Brush(ptr==P(&black));
}
static void __thiscall GetSize(DC*,int* w,int* h) { Trace('s'); *w=area.width; *h=area.height; }
static void __thiscall PaintRect(DC*,int x,int y,int w,int h) { Rectangle(x,y,w,h); }
static BOOL WINAPI InvalidateWindow(HWND hwnd,const RECT* rect,BOOL erase) {
    Check(P(hwnd)==31);
    Invalidate(erase,rect);
    return TRUE;
}
static HCURSOR WINAPI ClearCursor(HCURSOR p) { Check(!p); Trace('Z'); return nullptr; }
static U __thiscall Fallback(Window* self,U msg,U w,U l) { Check(self==&view); return Base(msg,w,l); }
static U __thiscall Test(void*) { Trace('T'); return 0; }
static void __thiscall Present(void*,U flags) { Trace('P',flags); }
static void __thiscall Render(void*) { Trace('r'); }
static void __thiscall Lost(void*,bool final) { Trace('L',final); }
static void __stdcall Lose(void*) { Trace('l'); }
static void Shutdown() { Trace('S'); }
static void __thiscall ReleaseDevice(void*,U flags) { Check(flags==1); }
static void __thiscall ReleaseIndices(U* self,U flags) { Check(flags==1); Trace('i',self[1]); }

template<class Fn> static void Hook(U addr,Fn fn) { HookJump(addr,reinterpret_cast<void*>(fn)); }
static void PrepareViewport() {
    Prepare();
    Initialize();
    context.last=context.end=context.first;
    device[1]=device[2]=P(device+1);
    device[0x18/4]=P(&client);
    slots[0]=Address(ReleaseDevice);
    slots[0x74/4]=Address(Test);
    slots[0x88/4]=Address(Present);
    clientTable[0x210/4]=Address(Render);
    clientTable[0x218/4]=Address(Lost);
    dcTable[0x3c/4]=Address(SetBrush);
    dcTable[0xe8/4]=Address(GetSize);
    dcTable[0xc4/4]=Address(PaintRect);
    attachmentTable[1]=Address(DeleteAttachment);
    At(0x15781e8)=P(&black);
    Hook(0x4332a0,Device);
    Hook(0xcbef10,WideText);
    Hook(0x42f8e0,MakeWindow);
    Hook(0xcd4930,DeleteWindow);
    Hook(0xcdd580,BeginPaint);
    Hook(0xcdd670,EndPaint);
    Hook(0xcd5af0,Fallback);
    Hook(0x4454d0,Lose);
    Hook(0x4456f0,Shutdown);
    Hook(0x4bf610,ClearCache);
    SetImport(0x10c57ec,reinterpret_cast<void*>(InvalidateWindow));
    SetImport(0x10c58dc,reinterpret_cast<void*>(ClearCursor));
}
static U V(U slot,std::initializer_list<U> args={}) { return Call(view.vt[slot/4],{0,P(&view)},args); }
static void Construct(bool parent,const char* name,Dimensions size) {
    Wide text{};
    Call(0xb80460,{},{P(&text),P(name)});
    Call(0x4344b0,{0,0,0,0,P(&text)});
    Check(!text.text[0] && !text.length && text.capacity==7);
    Check(Call(0x433a90,{},{P(&view),U(parent),P(name),P(&size)})==P(&view));
    Check(!view.attachment && P(view.vt)==0x133f94c);
    U table=V(0x18);
    Check(table==0x133f810 && V(0x18)==table && At(table)==0x12e7e58);
    U* entries=reinterpret_cast<U*>(At(table+4));
    for (U i=0; i<2; ++i) {
        U* e=entries+i*5;
        Check(e[2]==(i?0x433c80u:0x433bd0u) && !e[3] && e[4]==(i?0x1578134u:0x1578144u));
        Trace('t',e[0],e[1],i);
    }
    V(0x20c,{1});
    V(0x210);
    V(0x214);
    V(0x218,{1});
    Trace('N',V(0x21c));
}
static void Configure(bool active,bool paint,bool visible,bool cursor,bool windowsCursor) {
    At(0x18f3238)=active ? P(renderer) : 0;
    Flag(0x15)=visible;
    Flag(0x1c)=visible;
    Flag(0x1d)=paint;
    Stored(0x288)={cursor ? labels+7 : nullptr,nullptr};
    *reinterpret_cast<uint8_t*>(0x18ca476)=windowsCursor;
}
static void Refresh(bool erase,int x,int y) {
    At(P(&view)+0x108)=handle?31:0;
    device[0x18/4]=P(&view);
    Check(CallDevice(0x14)&255);
    int rect[4]{x,y,area.width,area.height};
    V(0xf0,{erase,P(rect)});
    device[0x18/4]=P(&client);
}
static void Attach() { view.attachment=reinterpret_cast<U*>(&attachment); }
static void Erase() {
    DC dc{dcTable};
    U event[9]{};
    event[8]=P(&dc);
    Call(At(0x15279e4),{0,P(&view)},{P(event)});
}
static void Paint() {
    Call(At(0x15279d0),{0,P(&view)},{0});
    Trace('v',bool(view.attachment));
}
static U Message(U message,U w,U l) { return V(0x1f0,{message,w,l}); }
static void ReleaseWindow() { V(4,{0}); }
static void ShutdownCases() {
    U vt[]{Address(ReleaseIndices)};
    U first[]{P(vt),1}, second[]{P(vt),2};
    for (int i=0; i<4; ++i) {
        Configure(true,false,false,false,false);
        At(0x18ccb04)=(i&1)?P(first):0;
        At(0x18cd428)=(i&2)?P(second):0;
        Call(0x433a30);
        Check(!At(0x18ccb04) && !At(0x18cd428) && !At(0x18f3238));
    }
    Finish();
}
} // namespace device_test
#include "../cd3dwindow_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return device_test::Run(argc>1 ? std::atoi(argv[1]) : 4096);
}

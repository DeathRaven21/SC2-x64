#include "renviewport.h"
#include "display_fixture.h"
#include "classic_locale.h"
#include "../gamewindows_fixture.h"

namespace gamewindows {
using bvser32::Word;
using renview::Address;
using renview::Hook;
using Extent=renview::Size;
static U frames[2],nextFrame,view;
static U frameTable[0x210/4]{},splashTable[2],splash=P(splashTable);
static U appTable[23],app=P(appTable),inputTable[2],input=P(inputTable);
static U deviceTable[0xf0/4],device=P(deviceTable),dcTable[0xec/4],black;
static display32::Context32 mode{};
static display32::Head32 heads[2]{};
static U Index(U self) { Check(self==frames[0] || self==frames[1]);return self!=frames[0]; }
static U __stdcall NewFrame(U self,const char* title,const int* position,const Extent* size,int style) {
    Check(nextFrame<2 && self);
    frames[nextFrame]=self;
    Word(self)=P(frameTable);
    Created(nextFrame++,title,position[0],position[1],size->width,size->height,style);
    return self;
}
static void __thiscall Set(U self,int w,int h) { Check(!Index(self));SetSize(w,h); }
static void __thiscall Get(U self,int* w,int* h) { Check(!Index(self));gamewindows::Size(*w,*h); }
static void __thiscall MaximizeFrame(U self,U value) { Check(!Index(self));Maximize(value); }
static void __thiscall Visible(U self,U visible) { Show(Index(self),visible); }
static void __thiscall Drop(U self) { Destroy(Index(self)); }
static U __thiscall Window(U self) { return 16+Index(self); }
static void __thiscall HideSplash(U self,U owned) { Check(self==P(&splash) && owned==1);Dismiss(); }
static void __thiscall Child(U self,U parent,int id,int* p,const Extent* s,int style,const wchar_t** name) {
    Check(parent==frames[0] && id==-1 && p[0]==-1 && p[1]==-1 && !style);
    Check(std::wstring(Title(),Title()+std::strlen(Title()))==*name);
    view=self;
    Word(self+0x2c)=parent;
    Word(self+0x108)=0x123;
    View(s->width,s->height);
}
static void __thiscall ReleaseChild(U self) { Check(self==view); }
static void __thiscall Paint(U self,U target) {
    Check(target==view);Word(self)=P(dcTable);BeginPaint();
}
static void __thiscall EndPaint(U) {}
static void __thiscall SetBrush(U,U ptr) {
    Check(ptr==P(&black) || ptr==0x15782ac);
    Brush(ptr==P(&black));
}
static void __thiscall PaintSize(U,int* w,int* h) { *w=width;*h=height; }
static void __thiscall PaintRect(U,int x,int y,int w,int h) { Rectangle(x,y,w,h); }
static U __cdecl DeviceOwner() { return P(&device); }
static void __thiscall SetBlank(U self,U active) { Check(self==P(&device));Blank(active); }
static U __cdecl MakeDevice() {
    Device(mode.option08,mode.heads.size());
    for (auto& head:mode.heads)
        Head(head.mode.width,head.mode.height,head.mode.refresh,P(head.focusWindow),P(head.deviceWindow));
    return Fail()?0:0x1123;
}
static void __thiscall InitializeDevice(U self,U window) {
    Check(self==P(&device) && view==window && bool(renview::Flag(view,0x194))==Dual());
    Initialize();
}
static void __thiscall SetFocusOwner(U self) { Check(self==view && self==Word(0x18ca588));Focus(); }
static void __thiscall AddInput(U self,U target,U frame) {
    auto index=Index(frame);
    Check(self==P(&input) && target==(index?frame:view));
    Attach(index);
}
static U __thiscall ProcessIdle(U self) { Check(self==P(&app));return Idle(); }

struct Original {
    Original() {
        frameTable[0x174/4]=Address(Window);
        frameTable[0x198/4]=Address(Get);
        frameTable[0x1a4/4]=Address(Set);
        frameTable[0x20c/4]=Address(MaximizeFrame);
        frameTable[0x7c/4]=Address(Visible);
        frameTable[0x2c/4]=Address(Drop);
        splashTable[1]=Address(HideSplash);
        appTable[0x58/4]=Address(ProcessIdle);
        inputTable[1]=Address(AddInput);
        deviceTable[0xe8/4]=Address(SetBlank);
        deviceTable[3]=Address(InitializeDevice);
        dcTable[0x3c/4]=Address(SetBrush);
        dcTable[0xe8/4]=Address(PaintSize);
        dcTable[0xc4/4]=Address(PaintRect);
        Word(0x15781e8)=P(&black);
        Word(0x157841c)=P(&app);
        Word(0x1578144)=0x2792;
        Hook(0xc99830,NewFrame);
        Hook(0x42f8e0,Child);
        Hook(0xcd4930,ReleaseChild);
        Hook(0xcdd580,Paint);
        Hook(0xcdd670,EndPaint);
        Hook(0x4332a0,DeviceOwner);
        Hook(0xb95e10,MakeDevice);
        Hook(0xcd0810,SetFocusOwner);
        Hook(0x527750,Log);
        U event[8]{};
        Check(Call(0xca4ed0,{0,P(event)},{0})==P(event));
        Check(event[0]==0x12e7010 && event[3]==Word(0x1578144) && !event[5]);
        Call(0x4e87e0,{0,P(event)});
    }
    void Create(int argc,const char* const* argv) {
        U owner[0x98/4]{};
        int position[]{X(),Y()};
        stats32::Text title{};
        stats32::Init(title,Title());
        Word(0x16875a0)=U(argc);Word(0x16875a4)=P(argv);
        Word(0x18ceff4)=Splash()?P(&splash):0;
        Word(0x18ca5d0)=Input()?P(&input):0;
        Word(0x18f3238)=Word(0x18ca588)=Word(0x18ca4d8)=0;
        frames[0]=frames[1]=nextFrame=view=0;
        mode.heads.first=heads;
        mode.heads.last=mode.heads.cap=heads+1+Dual();
        heads[0].mode={U(W()),U(H()),75};
        heads[1].mode={1200,730,60};
        heads[0].fullscreen=Full();
        heads[1].fullscreen=SecondFull();
        bool ok=Call(0xc9c320,{},{P(owner),P(&title),U(Max()),P(position),P(&mode)})&255;
        Check(!Word(0x18ceff4) && nextFrame==1+U(Dual()));
        State(ok,owner[0x4c/4],owner[0x50/4],Word(0x18ca588));
        Check(view && !Word(view+0x124));
        Word(0x18ca588)=0;
        Call(0x9ff530,{0,view},{1});
        while (nextFrame) Call(0xefe003,{},{frames[--nextFrame]});
        stats32::Take(title);
    }
};
} // namespace gamewindows

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    renview::Prepare();
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return gamewindows::Run<gamewindows::Original>(argc,argv);
}

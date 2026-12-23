#include "classic_locale.h"
#include "console.h"
#include "display_fixture.h"
#include "bvser.h"
#include "../gamedisplaycommands_fixture.h"

namespace displaycmd {
using display32::Context32;
using bvser32::Word;
static U mainTable[132],mainFrame=P(mainTable),clientTable[105],client=P(clientTable);
static U rendererTable[3],renderer=P(rendererTable),deviceTable[60],device=P(deviceTable);
static U prefsTable[5],prefs=P(prefsTable);
static Context32 mode;
static bool Configuring() { return *reinterpret_cast<unsigned char*>(0x18cad4e); }
static U GetPrefs() { return P(&prefs); }
static int __thiscall Int(U self,const stats32::Text* key,int fallback) {
    Check(self==P(&prefs));
    if (!std::strcmp(key->c_str(),"Windows.Main.Previous.width")) {
        Check(fallback==MinWidth());
        return Stored()?SavedWidth():fallback;
    }
    Check(!std::strcmp(key->c_str(),"Windows.Main.Previous.height") && fallback==MinHeight());
    return Stored()?SavedHeight():fallback;
}
static U GetDevice() { return P(&device); }
static Context32* __thiscall Active(U self) { Check(self==P(&renderer));Context();return &mode; }
static void __thiscall DrawBlank(U self) { Check(self==P(&device));Blank(); }
static U __thiscall Apply(U self,const Context32* next) {
    Check(self==P(&device) && Configuring() && next!=&mode && next->heads.first!=mode.heads.first);
    NewMode(*next);
    return 1;
}
static void __thiscall SetStyle(U self,U style) { Check(self==P(&mainFrame));Style(style); }
static void __thiscall SetMax(U self,U flag) { Check(self==P(&mainFrame));Maximize(flag!=0); }
static void __thiscall Redraw(U self,U erase,U rect) { Check(self==P(&mainFrame) && !rect);Refresh(erase!=0); }
static void __thiscall Move(U self,int x,int y,int w,int h,U flags) {
    if (self==P(&mainFrame)) Resize(x,y,w,h,flags);
    else { Check(self==P(&client));Size(x,y,w,h,flags); }
}
static void __thiscall SetClientSize(U self,int w,int h) { Check(self==P(&mainFrame));SaveSize(w,h); }
static U __thiscall Window(U self) { Check(self==P(&mainFrame));return 0x34; }
static U __stdcall GetRect(U key,RECT* out) {
    Check(key==0x34 || key==0x77);
    Rect(key);
    *out={-5,19,327,592};
    return 1;
}
static U __stdcall ClipRect(const RECT* rect) {
    if (rect) Clip(rect->left,rect->top,rect->right,rect->bottom);
    else Release();
    return 1;
}
static U __stdcall Position(U handle,int order,int x,int y,int w,int h,U flags) {
    Check(handle==0x34 && order==-2 && !x && !y && !w && !h && flags==3);
    Topmost();
    return 1;
}
static void __cdecl ExecuteText(const char* fmt,...) {
    char text[256]{};
    va_list args;
    va_start(args,fmt);
    std::vsnprintf(text,sizeof(text),fmt,args);
    va_end(args);
    Command(text);
}
template<class T> static void* Fn(T fn) { return reinterpret_cast<void*>(fn); }

struct Original {
    Original() {
        console32::SetupCommands();
        stats32::PrepareValues();
        prefsTable[4]=P(Fn(Int));
        mainTable[0x84/4]=P(Fn(SetStyle));
        mainTable[0xf0/4]=P(Fn(Redraw));
        mainTable[0x174/4]=P(Fn(Window));
        mainTable[0x1a0/4]=clientTable[0x1a0/4]=P(Fn(Move));
        mainTable[0x1a4/4]=P(Fn(SetClientSize));
        mainTable[0x20c/4]=P(Fn(SetMax));
        rendererTable[2]=P(Fn(Active));
        deviceTable[0xbc/4]=P(Fn(Apply));
        deviceTable[0xec/4]=P(Fn(DrawBlank));
        HookJump(0xaca9b0,Fn(GetPrefs));
        HookJump(0x4332a0,Fn(GetDevice));
        HookJump(0xac6ca0,Fn(Option));
        HookJump(0x421000,Fn(ExecuteText));
        SetImport(0x10c585c,Fn(Position));
        SetImport(0x10c58ac,Fn(GetRect));
        SetImport(0x10c5864,Fn(ClipRect));
        Word(0x18f3238)=P(&renderer);
        Word(0x18ca4d8)=P(&mainFrame);
        Word(0x18ca588)=P(&client);
        for (auto c:commands) Call(c.init);
    }
    void DescribeCommand(CommandName c) {
        auto* cmd=console32::FindCommand(c.name);
        Check(cmd);
        Describe(cmd->name,cmd->help);
    }
    void Begin() {
        Word(0x151dc38)=MinWidth();
        Word(0x151dc3c)=MinHeight();
        auto input=Mode();
        mode.Init(input.api);
        mode.adapter=input.adapter;
        mode.vsync=input.vsync;
        mode.heads.Allocate(input.HeadCount());
        for (U i=0;i<input.HeadCount();++i) {
            auto& head=mode.heads.first[i];
            head.Init(input.GetHead(i));
            head.Extra(input.GetHead(i));
        }
    }
    void Execute(const char* name,const char* arg,U n) {
        console32::TempArgs args;
        args.Push(name);
        if (n) args.Push(arg);
        if (n==1) args.Push("extra");
        auto* cmd=console32::FindCommand(name);
        Call(cmd->value,{},{P(&args)});
        Check(!Configuring());
    }
    void End() {
        Check(mode.heads.first->mode.width==1280);
        mode.Destroy();
    }
    ~Original() {
        for (auto c:commands) {
            Call(c.shutdown);
            Check(!console32::FindCommand(c.name));
        }
        console32::FinishCommands();
    }
};
} // namespace displaycmd
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return displaycmd::Run<displaycmd::Original>(argc,argv);
}

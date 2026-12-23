#include "display_fixture.h"
#include "gamewindow_prefs.h"
#include "bvser.h"
#include "../gamewindowmessages_fixture.h"

namespace frameevents {
using display32::Context32;
using display32::Head32;
static U clientTable[0x1a4/4],client=P(clientTable),frame[0x17c/4],frameTable[0x1a8/4];
static U rendererTable[0x78/4],renderer=P(rendererTable),ownerTable[0xf0/4],owner=P(ownerTable);
static Context32 mode;
static auto& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
static auto& At(U address) { return *reinterpret_cast<U*>(address); }
static Context32* __thiscall Active(U self) { Check(self==P(&renderer));Context();return &mode; }
static U __thiscall Ready(U self) { Check(self==P(&renderer));return Status(); }
static U __cdecl Owner() { return P(&owner); }
static void __thiscall SetBlank(U self,U state) { Check(self==P(&owner));BlankFrames(state!=0); }
static void __thiscall DrawBlank(U self) { Check(self==P(&owner));Blank(); }
static U __thiscall Apply(U self,const Context32* config) {
    Check(self==P(&owner) && config!=&mode && mode.heads.first!=config->heads.first);
    Reset(*config);
    return 1;
}
static void __thiscall GetSize(U self,int* w,int* h) { Check(self==P(frame));Client(*w,*h); }
static void __thiscall SetSize(U self,int w,int h) { Check(self==P(frame));Set(w,h); }
static void __thiscall Resize(U self,int x,int y,int w,int h,U flags) {
    Check(self==P(&client));
    Size(x,y,w,h,flags);
}
static U __thiscall Window(U self) { Check(self==P(frame));return 0x1234; }
static U __stdcall GetRect(U handle,RECT* rect) {
    Check(handle==0x1234);
    Bounds();
    *rect={-11,20,width+7,height+16};
    return 1;
}
static U __stdcall SetClip(const RECT* rect) {
    if (rect) Clip(rect->left,rect->top,rect->right,rect->bottom);
    else Release();
    return 1;
}
static int __cdecl Integer(const char* key) { return Option(key); }
static void __fastcall Execute(const char* key) { Command(key); }
static U __thiscall Process(U self,U m,U w,U l) { Check(self==P(frame));return Handler('p',m,w,l); }
static U __thiscall Fallback(U self,U m,U w,U l) { Check(self==P(frame));return Handler('d',m,w,l); }

template<class T> static void* Fn(T fn) { return reinterpret_cast<void*>(fn); }

struct Original {
    frame32::Prefs prefs;
    Original() {
        frame[0]=P(frameTable);
        frameTable[0x174/4]=P(Fn(Window));
        frameTable[0x198/4]=P(Fn(GetSize));
        frameTable[0x1a4/4]=P(Fn(SetSize));
        clientTable[0x1a0/4]=P(Fn(Resize));
        rendererTable[2]=P(Fn(Active));
        rendererTable[0x74/4]=P(Fn(Ready));
        ownerTable[0xbc/4]=P(Fn(Apply));
        ownerTable[0xe8/4]=P(Fn(SetBlank));
        ownerTable[0xec/4]=P(Fn(DrawBlank));
        HookJump(0x4332a0,Fn(Owner));
        HookJump(0xac6ca0,Fn(Integer));
        HookJump(0x420dc0,Fn(Execute));
        HookJump(0xcf4230,Fn(Process));
        HookJump(0xcd1c50,Fn(Fallback));
        SetImport(0x10c5864,Fn(SetClip));
        SetImport(0x10c58ac,Fn(GetRect));
        At(0x18ca4d8)=P(frame);
    }
    void Begin(Case c) {
        Byte(P(frame)+0x179)=Byte(P(frame)+0x17b)=0;
        Byte(P(frame)+0x17a)=c.Maximized();
        Byte(0x18cad4e)=c.Configuring();
        At(0x18ca588)=c.Client()?P(&client):0;
        At(0x18f3238)=c.Renderer()?P(&renderer):0;
        auto input=c.Display();
        mode.Init(input.api);
        mode.adapter=input.adapter;
        mode.vsync=input.vsync;
        mode.heads.Allocate(input.HeadCount());
        for (U i=0;i<input.HeadCount();++i) {
            Head32& head=mode.heads.first[i];
            head.Init(input.GetHead(i));
            head.Extra(input.GetHead(i));
        }
    }
    void Send(bool fallback,U message,U w,U l) {
        auto result=Call(fallback?0xc99dc0:0xc99e30,{0,P(frame)},{message,w,l});
        State(result,Byte(P(frame)+0x179),Byte(P(frame)+0x17a),Byte(P(frame)+0x17b));
    }
    void Stored() {
        Prefs(prefs.ReadInt("Windows.Main.width",-1),prefs.ReadInt("Windows.Main.height",-2),
              prefs.ReadBool("Windows.Main.maximized",false));
    }
    void End() {
        Check(mode.heads.first->mode.width==1280 && mode.heads.first->mode.height==720);
        mode.Destroy();
        mode.Init(1);
        Call(0xc9ea20);
        mode.Destroy();
    }
};
} // namespace frameevents

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return frameevents::Run<frameevents::Original>(argc,argv);
}

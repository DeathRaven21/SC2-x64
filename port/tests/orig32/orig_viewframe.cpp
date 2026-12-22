#include "maui_control.h"
#include "../viewframe_fixture.h"

namespace mauitest {
using bvser32::Word;
using maui32::Byte;
struct Original : maui32::State {
    static inline const FramePlan* plan;
    static inline U view[0x920/4],ui[13],uiV[15],cursor[18],client[1],clientV[3],driver[12],window[8];
    static inline U camera[1],cameraV[38],session[0x530/4],scene[18];
    U self=P(view),control=self+0x28;
    static int __cdecl Key(int code) { return plan->Key(code); }
    static void __stdcall UpdateCursor(U owner) { Check(owner==P(view));std::printf(" U"); }
    static void __cdecl Refresh() { std::printf(" H"); }
    static U __thiscall Cursor(U) { return P(cursor); }
    static U __thiscall Driver(U) { std::printf(" W");return P(driver); }
    static int __stdcall Read(int* p) {
        std::printf(" P");p[0]=plan->px;p[1]=plan->py;return 1;
    }
    static int __stdcall MovePointer(int x,int y) { std::printf(" m%d,%d",x,y);return 1; }
    static void __thiscall Orbit(U,float* p) { TraceCamera('o',p[0],p[1]); }
    static void __thiscall Adjust(U,float value) { std::printf(" a%x",Bits(value)); }
    static void __thiscall Shift(U,float* p) { TraceCamera('t',p[0],p[1]); }
    static void __thiscall Scroll(U,float* p,U keyboard) {
        TraceCamera(keyboard&255?'s':'p',p[0],p[1]);
    }
    static void __thiscall Reset(U) { std::printf(" R"); }
    static float __thiscall Distance(U) { std::printf(" D");return 512; }
    static const char* __thiscall Name(U) { std::printf(" N");return "Aux"; }
    Original() {
        Run(frameScript);
        Construct(control,"widget");
        Call(0xa324a0,{self+0x8e4});
        ui[0]=P(uiV);uiV[14]=P((void*)Cursor);ui[12]=P(vm.wrapper);
        Word(0x18ca5d0)=P(ui);
        client[0]=P(clientV);clientV[2]=P((void*)Driver);
        driver[10]=P(window);
        Word(0x18f3238)=P(client);
        Word(0x18f33d0)=13;
        view[0x7d0/4]=P(session);
        camera[0]=P(cameraV);
        cameraV[1]=P((void*)Name);
        cameraV[20]=P((void*)Distance);
        cameraV[28]=P((void*)Orbit);
        cameraV[29]=P((void*)Adjust);
        cameraV[30]=P((void*)Shift);
        cameraV[33]=P((void*)Reset);
        cameraV[36]=P((void*)Scroll);
        view[0x15c/4]=P(camera);
        HookJump(0x9a5820,(void*)Key);
        HookJump(0xc20e40,(void*)UpdateCursor);
        HookJump(0x9b6dc0,(void*)Refresh);
        SetImport(0x10c5878,(void*)Read);
        SetImport(0x10c5874,(void*)MovePointer);
        Call(0x10984e0);Call(0x1098500);
        Check(Word(0x15a0b50)==0 && Word(0x15a0b54)==Bits(1) &&
              Word(0x15a0b58)==Bits(1) && Word(0x15a0b5c)==0);
    }
    ~Original() {
        Call(0x9ef9f0,{0,0,0,0,self+0x8e4});
        Word(0x18ca5d0)=Word(0x18ca548)=0;
        Delete(control);
    }
    void Begin(const FramePlan& p) {
        plan=&p;
        Run("result='' elapsed=0");
        Byte(self+0x914)=p.keyboard;Byte(0x18ca540)=p.controller;
        Byte(self+0x855)=p.inside;Byte(self+0x856)=p.turning;
        Byte(0x18ca547)=p.alternate;Byte(0x18f3d14)=p.blockPan;Byte(0x18f3b25)=p.blockCursor;
        Byte(self+0x860)=p.primary;Byte(self+0x170)=p.secondary;
        Byte(0x18f5634)=p.captured;Byte(self+0x8b7)=p.icons;
        Byte(0x18cad41)=p.freeCamera;Byte(0x151dc46)=p.reset;
        Byte(self+0x8e1)=p.active;Byte(self+0x8e2)=p.refresh;
        Byte(P(window)+0x14)=p.edge;Byte(0x151de0c)=p.allowEdge;Byte(0x151dc47)=p.allowArrows;
        Byte(0x18cf224)=p.offset;
        window[6]=1920;window[7]=1080;
        Word(0x18cf24c)=p.l;Word(0x18cf250)=p.t;Word(0x18cf254)=p.w;Word(0x18cf258)=p.h;
        if (!p.offset) { window[6]=p.w;window[7]=p.h; }
        Word(self+0x87c)=Bits(p.sx);Word(self+0x880)=Bits(p.sy);
        Word(0x151de70)=Bits(p.pan);Word(0x151de74)=Bits(p.panScale);
        Word(0x151de78)=Bits(p.rotate);Word(0x151de7c)=Bits(p.rotateScale);
        Word(0x18f5640)=Word(0x18f5644)=0;Word(0x18f5648)=11;Word(0x18f564c)=13;
        Word(0x18f5638)=16;Word(0x18f563c)=90;
        *reinterpret_cast<short*>(self+0x862)=-2900;
        *reinterpret_cast<short*>(self+0x864)=7211;
    }
    void Tick(const FramePlan&,int hover,float dt) {
        Word(0x18ca548)=hover?P(scene):0;
        scene[17]=hover==1?13:17;
        int top=vm.Top();
        Call(0xc27940,{0,control},{Bits(dt)});
        if (vm.Top()!=top) std::fprintf(stderr,"n=%u dt=%g top=%d post=%d result=%s\n",plan->n,dt,top,vm.Top(),Result().c_str());
        Check(vm.Top()==top);
        Call(0x46f8c0,{},{vm.Get(),P("elapsed")});
        U elapsed=Word(Word(vm.Get()+0x20)-4);
        Call(0x426690,{},{vm.Get(),1});
        TraceFrame(Byte(self+0x8e1),Byte(self+0x8e2),Byte(self+0x856),Byte(self+0x8b7),
                   Byte(0x18f5634),int(Word(0x18f5640)),int(Word(0x18f5644)),
                   Word(self+0x87c),Word(self+0x880),elapsed,Result());
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::Prepare();
    Call(0xb661b0);
    int status=mauitest::FrameCases<mauitest::Original>(argc,argv);
    maui32::Finish();
    return status;
}

#include "maui_frame.h"
#include "console_args.h"
#include "shape_batch.h"
#include "../uimanagerhit_fixture.h"

namespace mauitest {
struct Original : FrameRoot {
    static inline HitTrial* sample=nullptr;
    static U __cdecl Mouse(int* p) {
        sample->Mouse(p[0],p[1]);
        return P(p);
    }
    static void __thiscall Local(U* w,int* x,int* y) { sample->Translate(w[1],*x,*y); }
    static void __thiscall Dimensions(U* w,int* x,int* y) { sample->Size(w[1],*x,*y); }
    static void __stdcall Solid(U* ref) { std::printf("color %08x ",Word(ref[0]+0x20)); }
    U m=Call(0xa4c470),table[0x19c/4]{},windows[2][2]{};
    shapes::Session target;
    U Frame(U i) { return Word(Word(m+8)+i*8); }
    Original() {
        Run(hitSetup);
        Word(m+0x30)=userVM;
        HookJump(0xcd4760,reinterpret_cast<void*>(Mouse));
        HookJump(0x43a9d0,reinterpret_cast<void*>(Solid));
        table[0x180/4]=P(reinterpret_cast<void*>(Local));
        table[0x198/4]=P(reinterpret_cast<void*>(Dimensions));
        Word(m+0x64)=Word(m+0x60)+8;
        for (U i=0;i<2;++i) {
            windows[i][0]=P(table);
            windows[i][1]=i;
            Word(Word(m+0x60)+4*i)=P(windows[i]);
            U slot[2]{};
            Create(slot);
            U f=slot[0];
            Check(f);
            Call(0xa4e2e0,{m+8,0,P(slot)});
            Call(0x9999f0,{P(slot)});
            Word(f+0xfc)=8;
            Call(0x999cc0,{f},{100,90});
            Word(f+0x148)=i;
            Call(Slot(m,17),{0,m},{i});
        }
        Call(0x9a4d80,{0x18ecc24,Frame(1)});
        Check(Call(0x9b70c0)==Frame(1));
    }
    ~Original() {
        Word(m+0x64)=Word(m+0x60);
        Call(0xa4c4f0);
        Check(!Call(0x9b70c0));
    }
    void Test(HitTrial& t) {
        sample=&t;
        U head=73,control=Frame(1);
        float x=-8,y=-9;
        Call(Slot(m,21),{0,m},{P(&head),P(&x),P(&y),P(&control)});
        U id=0;
        if (control) {
            if (head==73) { Check(control==Frame(1));id=9; }
            else {
                Check(head<2);
                id=control==Frame(head)?1:2;
                if (id==2) Check(control==Word(Frame(head)+0x44)-0x34);
            }
        }
        t.Report(head,x,y,id);
        Call(Slot(m,25),{0,m},{P(&target)});
        target.Flush();
        if (t.Log()) {
            dump=true;
            Call(0xa34d00);
            Call(0xa34ca0);
            console32::TempArgs show,script;
            show.Push("ShowStats");show.Push("input");
            Call(0xa340f0,{},{P(&show)});
            script.Push("UI_Lua");script.Push("emit('ok')");
            Call(0xa34520,{},{P(&script)});
            std::printf("[%s]",Result().c_str());
            Run("result=''");
            dump=false;
        }
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    // The text fixture normally captures quads for glyph comparisons.
    // Here the full primitive queue is the output under comparison.
    unsigned char saved[5];
    auto* quad=reinterpret_cast<void*>(0x43aff0);
    std::memcpy(saved,quad,sizeof saved);
    mauitest::PrepareFrame();
    std::memcpy(quad,saved,sizeof saved);
    shapes::InitShapes();
    int result=mauitest::HitCases<mauitest::Original>(argc,argv);
    mauitest::FinishFrame();
    return result;
}
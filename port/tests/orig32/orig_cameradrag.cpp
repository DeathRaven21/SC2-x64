#include "bvser.h"
#include "statvalues.h"
#include "../cameradrag_fixture.h"

namespace mauitest {
using bvser32::Word;
using bvser32::Slot;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    static inline U widget[0x160/4],controlV[10],camera[0xbb8/4],cameraV[38],cursor[18];
    static inline U uiV[15],ui[1],clientV[3],client[1],driver[12],windows[0x130/4];
    static inline U screenV[94],screen[1];
    static inline const DragPlan* plan;
    static inline int px,py;
    static inline const char* name;
    static inline float focus[3];
    U drag=0,link[2]{},event[15]{},world[0x538/4]{},slot=P(camera),list=0;
    static int __stdcall Read(int* p) { p[0]=px;p[1]=py;return 1; }
    static int __stdcall MovePointer(int x,int y) { Pointer(x,y);return 1; }
    static int __stdcall WindowRect(U head,int* p) {
        Check(head==1 || head==2);
        Window(head-1,p);
        return 1;
    }
    static U __thiscall Main(U) { return 1; }
    static U __thiscall Driver(U) { return P(driver); }
    static U __thiscall GetCursor(U) { return P(cursor); }
    static float __stdcall Get(U addr) {
        switch (addr-P(widget)) {
        case 0x70:return plan->left;
        case 0x98:return plan->top;
        case 0xc0:return plan->width;
        case 0xd4:return plan->height;
        default:std::abort();
        }
    }
    static void __thiscall Pan(U self,const float* p,U keyboard) {
        Check(self==P(camera));
        Scroll(p[0],p[1],keyboard&255);
    }
    static const char* __thiscall Name(U self) { Check(self==P(camera));return name; }
    static bool __thiscall HitTest(U self,float x,float y) {
        Check(self==P(widget)+0x28);
        return Hit(x,y);
    }
    static void __thiscall Target(U self,const float* p,float seconds) {
        Check(self==P(camera) && Bits(seconds)==0);
        std::memcpy(focus,p,12);
    }
    Original() {
        ui[0]=P(uiV);uiV[14]=P((void*)GetCursor);
        client[0]=P(clientV);clientV[2]=P((void*)Driver);
        screen[0]=P(screenV);screenV[93]=P((void*)Main);
        Word(0x18ca5d0)=P(ui);
        Word(0x18f3238)=P(client);
        Word(0x18ca4d8)=P(screen);
        SetImport(0x10c5878,(void*)Read);
        SetImport(0x10c5874,(void*)MovePointer);
        SetImport(0x10c58ac,(void*)WindowRect);
        HookJump(0x980340,(void*)Get);
        camera[0]=P(cameraV);
        cameraV[1]=P((void*)Name);
        cameraV[11]=P((void*)Target);
        cameraV[33]=0x9ba9f0;
        cameraV[36]=P((void*)Pan);
        widget[10]=P(controlV);
        controlV[9]=P((void*)HitTest);
        list=Call(0x9c12a0);
        Word(list+4)=P(&slot);
        Word(list+8)=Word(list+12)=P(&slot+1);
    }
    ~Original() {
        Word(list+4)=Word(list+8)=Word(list+12)=0;
        Word(0x18ca63c)=0;
    }
    void Attach() {
        link[0]=drag+4;link[1]=0;
        Word(drag+4)=P(link);
    }
    void Begin(const DragPlan& p) {
        plan=&p;
        std::memset(reinterpret_cast<void*>(0x18f5634),0,28);
        Byte(0x18cad42)=p.absolute;
        Byte(0x151dc46)=p.autoReset;
        Byte(0x18cad41)=p.freeCamera;
        cursor[17]=0x100;
        px=p.startX;py=p.startY;
        driver[10]=P(windows);
        driver[11]=P(windows)+(p.second?0x130:0x98);
        windows[0xa0/4]=2;
        Byte(P(camera)+0xb55)=1;
        Byte(P(camera)+0xb56)=0;
        float point[]{p.X(0),p.Y(0)};
        drag=Call(0xefe00e,{},{0x20});
        Check(Call(0xc1e700,{0,0,0,0,0,P(point)},
                   {drag,P(camera),P(widget),0xc2b6f0,0})==drag);
        Attach();
        Call(0xc1e4c0,{P(widget)},{1});
    }
    void Step(int x,int y,bool show) {
        if (show) Byte(P(cursor)+0x45)=1;
        px=x;py=y;
        Call(0xc1e690);
    }
    void Move(float x,float y) {
        event[2]=Bits(x);event[3]=Bits(y);
        Call(Slot(drag,2),{0,drag},{P(event)});
    }
    void Show() {
        ShowPointer(Byte(0x18f5634),int(Word(0x18f5640)),int(Word(0x18f5644)),
              int(Word(0x18f5648)),int(Word(0x18f564c)),Byte(P(cursor)+0x44),
              Byte(P(cursor)+0x45),Byte(P(camera)+0xb56));
        Byte(P(cursor)+0x44)=0;
    }
    void End(U mode) {
        if (!mode) Call(Slot(drag,4),{0,drag});
        if (mode==1) Call(Slot(drag,3),{0,drag},{P(event)});
        if (mode==2) {
            Check(Call(Slot(drag,0),{0,drag},{0})==drag);
            Call(0xbbc8a0,{},{drag});
        }
        Check(!link[0] && !link[1]);
    }
    void Mini(const DragPlan& p) {
        focus[0]=2;focus[1]=3;focus[2]=4;
        world[0x528/4]=Bits(7.25f);world[0x52c/4]=Bits(-11.75f);
        stats32::Text text{};
        stats32::Init(text,p.Name());
        U a[7]{};
        std::memcpy(a,&text,sizeof a);
        drag=Call(0xefe00e,{},{0x28});
        Check(Call(0xc1e930,{},{drag,a[0],a[1],a[2],a[3],a[4],a[5],a[6],P(widget)})==drag);
        Attach();
    }
    void FocusAt(float x,float y,U mask,U step) {
        Word(0x18ca63c)=mask&1?P(world):0;
        world[0x50c/4]=bool(mask&2);
        name=mask&4?plan->Name():"unrelated";
        world[0x510/4]=Bits(float(step)+.5f);
        world[0x514/4]=Bits(float(step)-12.f);
        world[0x518/4]=Bits(float(step*10));
        Move(x,y);
        Focus(focus[0],focus[1],focus[2],Float(world[0x528/4]),Float(world[0x52c/4]));
    }
    void Close(U mode) { End(mode); }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return mauitest::DragCases<mauitest::Original>(argc,argv);
}

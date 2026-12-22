#include "maui_control.h"
#include "../viewpad_fixture.h"

namespace mauitest {
using bvser32::Word;
using maui32::Byte;
inline Short& Half(U p) { return *reinterpret_cast<Short*>(p); }

// Exercise the two original Lua catch continuations with a caller frame
// containing only the unwind-state slot they write.
__attribute__((naked)) static U __cdecl Resume(U,U*) {
    __asm__ volatile("pushl %ebp; movl 12(%esp),%ebp; addl $4,%ebp; "
                     "calll *8(%esp); popl %ebp; retl");
}

struct Original : maui32::State {
    static inline U widget[0x920/4],session[0x530/4],owner[13],cameraV[52],camera[1],timerV[5],timer[1];
    static inline U entry[8],head[8],unit[5],current;
    static inline const PadPlan* plan;
    U self=P(widget),world=P(session),table;
    static U __thiscall Tracked(U) { std::printf(" T");return current; }
    static void __thiscall Stop(U) { std::printf(" S"); }
    static void __thiscall Focus(U,U selection,U tracking,float range,float seconds) {
        Check(selection==P(session)+0x4cc && (tracking&255)==1 && Bits(seconds)==0);
        Output("f",range);
    }
    static float __thiscall Distance(U) { std::printf(" D");return plan->distance; }
    static float __thiscall Map(U) { std::printf(" M");return plan->map; }
    static void __thiscall SetTarget(U,float v) { Output("t",v); }
    static void __thiscall SetScale(U,float v) { Output("s",v); }
    static void __thiscall Scroll(U,const float* p,U keyboard) {
        Check(!(keyboard&255));Output("p",p[0],p[1]);
    }
    static void __thiscall Orbit(U,const float* p) { Output("o",p[0],p[1]); }
    static void __thiscall Reset(U) { std::printf(" R"); }
    static void __thiscall Pointer(U,const float* p) { Output("c",p[0],p[1]); }
    static void __thiscall Viewport(U,float* origin,float* size) {
        std::printf(" V");plan->View(origin,size);
    }
    static const char* __thiscall Name(U) { std::printf(" N");return plan->Name(); }
    static int __thiscall Restart(U value,int ms,U once) {
        Check(value==P(timer) && ms==500 && (once&255)==1);
        std::printf(" A");
        if (plan->Clear()) Half(P(widget)+0x874)=Half(P(widget)+0x876)=Half(P(widget)+0x878)=0;
        return 1;
    }
    Original() {
        Run(padScript);
        Word(0x18ca5d0)=P(owner);
        owner[12]=P(vm.wrapper);
        widget[0x7d0/4]=world;
        widget[0x15c/4]=P(camera);
        widget[0x884/4]=P(timer);
        camera[0]=P(cameraV);
        timer[0]=P(timerV);
        timerV[4]=P((void*)Restart);
        cameraV[1]=P((void*)Name);
        cameraV[4]=P((void*)Viewport);
        cameraV[10]=P((void*)Stop);
        cameraV[13]=P((void*)Focus);
        cameraV[16]=P((void*)Tracked);
        cameraV[20]=P((void*)Distance);
        cameraV[23]=P((void*)Map);
        cameraV[28]=P((void*)Orbit);
        cameraV[33]=P((void*)Reset);
        cameraV[34]=P((void*)Pointer);
        cameraV[36]=P((void*)Scroll);
        cameraV[50]=P((void*)SetTarget);
        cameraV[51]=P((void*)SetScale);
        session[0x4d0/4]=P(head);
        entry[4]=P(unit)+8;
        U descriptor=Call(0xc1e330,{0,self});
        Check(Word(descriptor)==0x12e6e9c);
        table=Word(descriptor+4);
        for (U j=0;j<4;++j) {
            U e=table+20*j;
            Check(Word(e)==j && Word(e+4)==~0u && Word(e+8)==0xc27340 &&
                  Word(e+12)==0 && Word(e+16)==0x1577fc4);
        }
        Check(!Word(table+88));
        for (U address:{0xc276f6,0xc277cf}) {
            U slot=123;
            Check(Resume(address,&slot)==0xc277dc && slot==~0u);
        }
    }
    ~Original() { Word(0x18ca5d0)=0; }
    void Begin(const PadPlan& p) {
        plan=&p;
        Run("clear()");
        Byte(world+0x480)=p.first;Byte(world+0x489)=p.second;Byte(world+0x490)=p.third;
        Byte(world+0x488)=p.secondOn;Byte(world+0x4bc)=p.thirdOn;
        Byte(world+0x4c8)=p.focus;Byte(self+0x8b5)=p.disable;
        Byte(self+0x866)=p.pending;Byte(0x18f3b25)=p.blocked;
        Byte(0x18cad43)=p.snapBack;Byte(self+0x8bc)=p.sticky;
        Byte(0x18cad40)=p.invert;Byte(self+0x86c)=p.armed;Byte(self+0x86b)=p.trigger;
        Word(0x151de64)=Bits(p.lo);Word(0x151de68)=Bits(p.set);Word(0x151de6c)=Bits(p.hi);
        Word(0x151de3c)=Bits(p.threshold);Word(0x152b8e8)=Bits(p.rate);
        Word(0x151de04)=Bits(p.zoomRate);
        Word(self+0x8b8)=Bits(p.scale);Word(self+0x918)=p.state;
        Word(0x18f499c)=0;
        Half(self+0x862)=p.x;Half(self+0x864)=p.y;Half(self+0x868)=p.ry;
        Half(self+0x874)=p.tx;Half(self+0x876)=p.ty;Half(self+0x878)=p.zoom;
    }
    void Track(U kind) {
        head[0]=kind?P(entry):P(head);
        current=kind==2?P(unit):0;
        Call(0xc27060,{},{self});
    }
    void Pan(float dt) { Call(0xc27110,{0,0,0,0,self},{Bits(dt)}); }
    void Rotate(float dt) { Call(0xc271f0,{0,0,0,0,self},{Bits(dt)}); }
    void Timer(U id) {
        U event[6]{0,0,0,0,0,id};
        Call(Word(table+(id%4)*20+8),{0,self},{P(event)});
    }
    bool Snap(Short axis) { return Call(0xc273d0,{U(axis),0,0,0,self})&255; }
    void Zoom(float dt) {
        int base=vm.Top();
        Call(0xc27530,{},{self,Bits(dt)});
        Check(vm.Top()==base);
        std::printf(" %s",Result().c_str());
        for (auto key:{"amount","pressure"}) {
            Call(0x46f8c0,{},{vm.Get(),P(key)});
            U end=Word(vm.Get()+0x20);
            Check(Word(end-8)==3);
            std::printf(":%x",Word(end-4));
            Call(0x426690,{},{vm.Get(),1});
        }
    }
    void Show() {
        ShowPad(Half(self+0x862),Half(self+0x864),Half(self+0x874),Half(self+0x876),
                Half(self+0x878),Half(self+0x868),Byte(self+0x866),Byte(self+0x86c),
                Word(0x18f499c),Word(self+0x918));
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return mauitest::PadCases<mauitest::Original>(argc,argv);
}

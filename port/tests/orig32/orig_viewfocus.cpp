#include "maui_control.h"
#include "../viewfocus_fixture.h"

namespace mauitest {
using bvser32::Word;
using maui32::Byte;
struct Original : maui32::State {
    U view[0x920/4]{},self=P(view),owner[13]{},slots[15]{};
    static inline U cursor[18]{};
    static U __thiscall GetCursor(U) { return P(cursor); }
    static int __stdcall MovePointer(int x,int y) { PointerMoved(x,y);return 1; }
    Original() {
        Run(focusScript);
        owner[0]=P(slots);owner[12]=P(vm.wrapper);
        slots[14]=P((void*)GetCursor);
        Word(0x18ca5d0)=P(owner);
        Word(0x18f3b28)=self;
        SetImport(0x10c5874,(void*)MovePointer);
        Call(0xa324a0,{self+0x8e4});
    }
    ~Original() {
        Call(0x9ef9f0,{0,0,0,0,self+0x8e4});
        Word(0x18ca5d0)=Word(0x18f3b28)=0;
    }
    void Begin(const FocusPlan& p) {
        Run(p.init.c_str());
        Byte(self+0x8e1)=p.active;
        Byte(0x18f5634)=p.captured;
        Byte(0x18cad42)=p.disabled;
        Byte(0x18ca540)=p.controller;
        Word(0x18f5638)=p.i*37-140;Word(0x18f563c)=p.i*3+6;
        Byte(P(cursor)+0x45)=bool(p.i&16);Byte(P(cursor)+0x44)=0;
        Word(0x18f3414)=p.mask;
        for (U j=0;j<8;++j)
            stats32::Init(*reinterpret_cast<stats32::Text*>(0x18f3418+j*28),p.slot==j?p.name:"another");
    }
    int Allow(bool request) { return Call(0xbce340,{},{U(request)})&255; }
    void Lose() { Call(0xc28450,{},{self}); }
    void Gain() { Call(0xc285b0,{0,self}); }
    void Clear() { Call(0xc28680,{},{self}); }
    void Replace(const FocusPlan& p) { Run(p.replace.c_str()); }
    void Show() {
        auto& name=*reinterpret_cast<stats32::Text*>(self+0x8e4);
        FocusState(Byte(self+0x8e1),Byte(0x18f5634),Byte(P(cursor)+0x45),Byte(P(cursor)+0x44),
                   Word(self+0x904)==5,name.c_str());
    }
    void Finish() {
        Check(!vm.Top());
        std::printf(" %s",Result().c_str());
        Clear();
        for (U j=0;j<8;++j) Call(0x4034a0,{0,0x18f3418+j*28});
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    for (auto address:{0xb5d550,0x10699c0,0x10699e0,0xb661b0}) Call(address);
    int result=mauitest::FocusCases<mauitest::Original>(argc,argv);
    Call(0x10a0900);Call(0x10a08f0);
    return result;
}

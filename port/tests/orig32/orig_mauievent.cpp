#include "blueprint_types.h"
#include "entity_catch.h"
#include "statvalues.h"
#include "../mauievent_fixture.h"
#include <cstring>

namespace mauevent {
using bvser32::Word;
void Describe(U descriptor,U helper,U adapter,U lookup,U destroy) {
    U t=bptest::Describe(descriptor,4);
    Check(Call(bvser32::Slot(t,8),{0,t})==t && Call(lookup)==t);
    U temporary[0x78/4]{};
    Call(0x41f430,{},{P(temporary)});
    temporary[0]=Word(t);
    Check(Call(destroy,{0,P(temporary)},{0})==P(temporary));
    Call(0x41f430,{},{P(temporary)});
    temporary[0]=Word(t);
    Call(destroy+0x20,{0,0,0,0,P(temporary)});
    std::printf("%s",reinterpret_cast<const char*>(Word(t+0x64)));
    for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
        std::printf(" %d=%s",int(Word(p)),reinterpret_cast<const char*>(Word(p+4)));
    std::puts("");
    U value=2;
    for (U p:{P(&value),0u}) {
        U ref[2]{};
        Check(Call(helper,{},{P(ref),p})==P(ref));
        Check(ref[1]==t && ref[0]==p);
        ref[0]=ref[1]=0;
        Check(Call(adapter,{p,0,0,0,P(ref)})==P(ref));
        Check(ref[1]==t && ref[0]==p);
    }
}

void Test(U n) {
    script32::State ui;
    Check(!ui.Run(script));
    // The callback uses the table at +0x20 and the weak chain at +4.
    U control[0x118/4]{};
    blueprint32::Get(P(ui.wrapper),control+8,"view");
    for (U i=0;i<n;++i) {
        Sample s(i);
        U event[15]{s.type};
        std::memcpy(event+1,&s.idle,4);
        std::memcpy(event+2,&s.x,4);
        std::memcpy(event+3,&s.y,4);
        event[4]=s.rotation;event[5]=s.delta;
        event[6]=s.key;event[7]=s.raw;event[8]=s.modifiers;
        if (s.control) event[9]=P(control);
        event[10]=s.axis;
        event[11]=U(std::uint16_t(s.stickX))|(U(std::uint16_t(s.stickY))<<16);
        event[13]=s.trigger;event[14]=s.button;
        control[0x110/4]=s.repeater;
        bool result=(Call(0x9842e0,{0,P(control)},{P(event)})&255)!=0;
        Check(!ui.Top() && !control[1]);
        std::printf("%d %s\n",result,blueprint32::Result(ui).c_str());
        Check(!ui.Run("result=''"));
    }
    U event[15]{1};
    control[0x110/4]=0;
    Check(!ui.Run("view.HandleEvent=nil"));
    Check(!(Call(0x9842e0,{0,P(control)},{P(event)})&255));
    blueprint32::Release(control+8);
}
} // namespace mauevent

int main(int argc,char** argv) {
    using namespace mauevent;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    Call(0xb5d550);
    for (U start:{0x10863d0,0x10863f0,0x1086410}) Call(start);
    Call(0xb661b0);
    Describe(0x1569dfc,0x997e30,0x997a20,0x997fd0,0x996150);
    Describe(0x1569e20,0x997c50,0x997a50,0x997e10,0x9969c0);
    Describe(0x1569e48,0x997ab0,0x997a80,0x997df0,0x996c90);
    entitycatch32::CheckHandler(0x144fc44,0x988be6,0x988bb2,-24);
    Test(argc>1?std::atoi(argv[1]):2048);
    for (U stop:{0x10b95f0,0x10b95e0,0x10b95d0}) Call(stop);
}

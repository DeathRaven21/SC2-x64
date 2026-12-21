#include "blueprint_types.h"
#include "statvalues.h"
#include "../worldmotion_fixture.h"

namespace worldmotion {
using bvser32::Word;
static const Sample* sample;
static auto& Byte(U address) { return *reinterpret_cast<std::uint8_t*>(address); }
static U __cdecl Key(U key) {
    Check(key==0x20 || key==0x132);
    return key==0x20?sample->space:sample->slow;
}
static void __fastcall Trigger(std::uint8_t pressed) {
    Byte(0x18f33d8)=pressed;
    std::printf(" L");Show(pressed);
}
static void __thiscall Timer(void*,U ms,U once) { std::printf(" T");Show(ms);Show(once); }
static U __thiscall Mode(void*) { return sample->cameraMode; }
static float __thiscall Distance(void*) { return sample->distance; }
static void __thiscall Orbit(void*,float* xy) { ShowPair('O',xy[0],xy[1]); }
static void __thiscall Adjust(void*,float amount) { ShowValue('A',amount); }
static void __thiscall Pan(void*,float* xy) { ShowPair('P',xy[0],xy[1]); }
static void __thiscall Reset(void*) { std::printf(" R"); }
static void __thiscall SetPointer(void*,float* xy) { ShowPair('S',xy[0],xy[1]); }
static void __thiscall Zoom(void*,float amount) { ShowValue('Z',amount); }
static void __thiscall Strength(void*,float value) { ShowValue('G',value); }

void Test(U n) {
    script32::State ui;
    Check(!ui.Run(script));
    U owner[16]{},view[0x540/4]{},formation[32]{};
    owner[0x30/4]=P(ui.wrapper);
    Word(0x18ca5d0)=P(owner);
    Call(0x9c5d40,{0,0,0,0,P(formation)});
    view[0x41c/4]=P(formation);
    formation[0x38/4]=~0u;
    view[0x50c/4]=1;
    view[0x524/4]=~0u;
    view[0x528/4]=Bits(27);view[0x52c/4]=Bits(19);
    U vt[0xdc/4]{},camera[]{P(vt)},timer[]{P(vt)};
    auto slot=[&](U i,auto fn) { vt[i/4]=P(reinterpret_cast<void*>(fn)); };
    slot(0x10,Timer);slot(0x2c,Mode);slot(0x50,Distance);slot(0x70,Orbit);
    slot(0x74,Adjust);slot(0x7c,Pan);slot(0x84,Reset);slot(0x88,SetPointer);
    slot(0x8c,Zoom);slot(0xd8,Strength);

    // Use the supplied hit and absolute coordinates. The harness has no OS window.
    HookJump(0x9a5820,reinterpret_cast<void*>(Key));
    HookJump(0xbc3c30,reinterpret_cast<void*>(Trigger));
    Byte(0x18f3b25)=1;Byte(0x18cad42)=1;Byte(0x18f5634)=0;
    Word(0x151de3c)=Bits(125);Word(0x151de40)=Bits(.1f);Word(0x151de44)=Bits(.7f);
    for (U i=0;i<n;++i) {
        Sample p(i);
        sample=&p;
        Byte(0x18ca540)=p.controller;Byte(0x18ca547)=p.alternate;
        Byte(0x18cad41)=p.allowFar;Byte(0x18f4588)=p.blocked;
        Byte(0x151dc45)=p.rotateAllowed;Byte(0x151dc46)=p.reset;
        Word(0x18f5640)=27;Word(0x18f5644)=U(-18);
        Byte(0x18cad48)=p.invert;Byte(0x151de0f)=p.proportional;
        Byte(0x151de60)=p.allowRotate;Byte(0x18f33d8)=p.leftTrigger;
        U world[0x900/4]{},entity[8]{};
        U* w=world+0x28/4;
        Word(0x18f3b28)=P(world);
        blueprint32::Get(P(ui.wrapper),w+8,"world");
        auto byte=[&](U i)->auto& { return Byte(P(w)+i); };
        auto half=[&](U i)->auto& { return *reinterpret_cast<std::int16_t*>(P(w)+i); };
        w[0x130/4]=P(vt);w[0x134/4]=P(camera);w[0x7a8/4]=P(view);
        byte(0x82d)=p.inside;byte(0x82e)=p.turning;
        w[0x830/4]=Bits(17);w[0x834/4]=Bits(-7);
        byte(0x790)=p.waitLeft;byte(0x791)=p.waitRight;byte(0x793)=1;
        byte(0x842)=p.rotate;byte(0x843)=byte(0x844)=p.rightTrigger;w[0x848/4]=P(timer);
        half(0x83a)=54;half(0x83c)=32;half(0x84c)=17;half(0x84e)=-42;half(0x850)=55;
        U weak=P(w)+0x7a0;
        Call(0xab4ff0,{weak,P(entity)});
        Check(entity[2]==weak);
        U event[15]{p.type};
        event[4]=p.rotation;event[5]=120;event[8]=p.modifiers;event[9]=P(w);event[10]=p.axis;
        event[11]=std::uint16_t(p.x)|(U(p.y)<<16);event[12]=std::uint16_t(p.a)|(U(p.b)<<16);
        event[14]=14;
        Check(!ui.Run("result=''"));
        std::printf("%u",i);Show(Call(0xc223f0,{0,P(w)},{P(event)})&255);
        for (U j:{0x82d,0x82e,0x83e}) Show(byte(j));
        Show(w[0x830/4]);Show(w[0x834/4]);Show(Word(0x18f5640));Show(Word(0x18f5644));
        for (U j:{0x790,0x791,0x792,0x793,0x794}) Show(byte(j));
        Show(Word(weak)!=0);
        for (U j:{0x83a,0x83c,0x840,0x84c,0x84e,0x850}) Show(half(j));
        Show(Byte(0x18f33d8));Show(byte(0x843));Show(byte(0x844));
        Check(!ui.Top());
        std::printf(" %s\n",blueprint32::Result(ui).c_str());
        Call(0xab4ff0,{weak,0});
        Check(!entity[2]);
        blueprint32::Release(w+8);
    }
    Call(0x9c2560,{P(formation)});
}
} // namespace worldmotion

int main(int argc,char** argv) {
    using namespace worldmotion;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    Call(0xb5d550);
    for (U start:{0x10863d0,0x10863f0,0x1086410}) Call(start);
    Call(0xb661b0);
    Test(argc>1?std::atoi(argv[1]):4096);
    for (U stop:{0x10b95f0,0x10b95e0,0x10b95d0}) Call(stop);
}

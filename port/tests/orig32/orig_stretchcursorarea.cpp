#include "bvser.h"
#include "../stretchcursorarea_fixture.h"

namespace stretchcursor {
using bvser32::Word;
constexpr U self=0x18f4898;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U world[0x568/4]{},controller[20]{};
static bool device,shift;
static U __cdecl Stick() { return device?P(controller):0; }
static U __stdcall ControllerState(U p) { Check(p==P(controller));return p; }
static U __cdecl Key(U key) { Check(key==306);return shift; }
static void __stdcall Deselect(U player,U units,U endMode) {
    Check(player==P(world) && !Word(units+8) && endMode==1);
    Call(0x9c2560,{player+0x4cc});
    Call(0x9c5d40,{0,0,0,0,player+0x4cc});
}

struct OriginalArea {
    U units[3][0x720/4]{};
    OriginalArea() {
        Word(0x18ca63c)=P(world);
        for (unsigned i=0;i<3;++i) {
            units[i][0]=0x13a094c;
            units[i][0x1a8/4]=i+1;
            units[i][0x1c0/4]=0x13a09e4;
        }
    }
    void Begin(BrushTrial t) {
        std::memset(reinterpret_cast<void*>(self),0,0x108);
        Check(Call(0xc04400)==self);
        auto player=P(world);
        for (unsigned off:{0x4cc,0x4e4}) Call(0x9c5d40,{0,0,0,0,player+off});
        U out[3]{};
        for (unsigned i=0;i<3;++i) {
            units[i][0x668/4]=t.Attackers()&(1u<<i)?4:1;
            for (auto set:{player+0x4cc,player+0x4e4,self+0xf4})
                if (set!=player+0x4cc || (t.Selection()&(1u<<i)))
                    Call(0x9c5d70,{0,0,0,0,P(out)},{set,P(units[i])});
        }
        Byte(0x18ca540)=t.Pad();
        device=t.Device();
        shift=t.Shift();
        Byte(P(controller)+6)=t.A();
        Byte(P(controller)+8)=t.X();
        Byte(0x18f2557)=t.Trigger();
        Word(0x151df24)=t.Color();
        Word(0x151df28)=~t.Color();
        U color[4]{};
        U argb=t.Color()^0xff00ff00u;
        Call(0xc06f50,{P(color),argb});
        float raw[]{float((argb>>16)&255),float((argb>>8)&255),float(argb&255),float(argb>>24)};
        U scaled[4]{};
        Call(0xc075a0,{P(scaled),P(raw)});
        for (U j=0;j<4;++j) Check(CallSSE(0xc075e0,{P(scaled),j})==color[j]);
        U radius=Bits(float((argb>>4)&255)*.25f);
        Call(0xc04320,{player,0,0,0,0,0,radius});
        Check(Word(player+0x4f8)==radius);
        Call(0xc04330,{player},{color[0],color[1],color[2],color[3]});
        Call(0xc04310,{player,1});
        Word(self+0x100)=1;
        Word(self+0x104)=2;
    }
    void Mode(U request) { Call(0xc06fb0,{},{self,request}); }
    void Trace() {
        U p=P(world);
        Brush(Word(self+0x100),Byte(p+0x4f4),Word(self+0x104),Word(p+0x4d4),
              Word(p+0x4ec),Word(self+0xfc),
              {Word(p+0x4fc),Word(p+0x500),Word(p+0x504),Word(p+0x508)});
    }
    void End() {
        Call(0xc04570);
        for (unsigned off:{0x4cc,0x4e4}) Call(0x9c2560,{P(world)+off});
        for (auto& unit:units) Check(!unit[2]);
    }
};
} // namespace stretchcursor

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x9a31b0,reinterpret_cast<void*>(stretchcursor::Stick));
    HookJump(0x9a3530,reinterpret_cast<void*>(stretchcursor::ControllerState));
    HookJump(0x9a5820,reinterpret_cast<void*>(stretchcursor::Key));
    HookJump(0xa8c3f0,reinterpret_cast<void*>(stretchcursor::Deselect));
    return stretchcursor::Paint<stretchcursor::OriginalArea>(argc,argv);
}

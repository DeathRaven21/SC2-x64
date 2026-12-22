#include "frontend_scene.h"
#include "../stretchcursorline_fixture.h"

namespace stretchcursor {
using frontend32::Byte;
using frontend32::Word;
constexpr U self=0x18f4898;
static U camera[1]{},worldPoint[3]{};
static U __stdcall Interpolate(U dst) {
    std::memcpy(reinterpret_cast<void*>(dst),worldPoint,sizeof worldPoint);
    return dst;
}
static U __cdecl Cameras() { return 1; }
static U __stdcall Find(U manager,const char* name) {
    Check(manager==1 && !std::strcmp(name,"WorldCamera"));
    return P(camera);
}
static U __thiscall Project(U owner,U dst,U position) {
    Check(owner==P(camera) && std::memcmp(reinterpret_cast<void*>(position),worldPoint,12)==0);
    Word(dst)=worldPoint[0];Word(dst+4)=worldPoint[2];
    return dst;
}

struct OriginalLine {
    frontend32::Control icon,dash,child;
    U world[0x568/4]{},entity[8]{},map[16]{},methods[9]{},kid=child.Address();
    OriginalLine() {
        Word(0x18ca63c)=P(world);
        methods[8]=P(reinterpret_cast<void*>(Project));
        camera[0]=P(methods);
        Word(0x18f4e2c)=P(map);
        Word(P(world)+0x50c)=1;
        Word(P(world)+0x524)=~0u;
        HookJump(0x9ee4a0,reinterpret_cast<void*>(Interpolate));
        HookJump(0x9c12a0,reinterpret_cast<void*>(Cameras));
        HookJump(0x9c11a0,reinterpret_cast<void*>(Find));
    }
    void Begin(LineTrial t) {
        std::memset(reinterpret_cast<void*>(self),0,0x108);
        Check(Call(0xc04400)==self);
        Byte(self+4)=t.Enabled();
        Byte(0x18ca540)=0;
        Word(self+8)=icon.Address();
        Word(self+0xd0)=t.HasConnector()?dash.Address():0;
        Word(self+0xec)=t.Overlay()?icon.Address():0;
        Byte(P(map)+0x24)=t.Overlay();
        Byte(0x18f4e36)=t.Fading();
        if (t.Target()) Call(0xab4ff0,{self+0xd4,P(entity)});
        worldPoint[0]=Bits(float(t.X()));
        worldPoint[1]=Bits(12.5f);
        worldPoint[2]=Bits(float(t.Y()));
        Word(0x151df1c)=Bits(t.Speed());
        auto* r=icon.data;
        r[2]=t.X()-17;r[3]=r[2]+t.Width();
        r[4]=t.Y()+17;r[5]=r[4]+t.Height();
        auto* d=dash.data;
        d[2]=9;d[3]=9+t.Span();d[4]=7;d[5]=7+t.Thickness();
        d[8]=Bits(.625f);
        d[10]=P(&kid);d[11]=P(&kid)+(t.Child()?4:0);
        dash.Flag(0x78)=1;child.Flag(0x78)=0;
        dash.Flag(0xd0)=0;
        d[0xb4/4]=Bits(t.U0());d[0xb8/4]=Bits(.125f);
        d[0xbc/4]=Bits(t.U1());d[0xc0/4]=Bits(.625f);
        d[0xc8/4]=Bits(2);d[0xcc/4]=Bits(-3);
    }
    void Step(float x,float y) {
        Word(P(world)+0x528)=Bits(x);Word(P(world)+0x52c)=Bits(y);
        Call(0xc051d0,{0,self},{Bits(.25f)});
        std::array<U,4> uv{};
        Call(0xc07600,{P(uv.data()),dash.Address()});
        auto* d=dash.data;
        LineState(dash.Flag(0x78),child.Flag(0x78),dash.Flag(0xd0),
                  icon.data[2],icon.data[4],d[2],d[4],d[3],d[5],d[8],d[0xc8/4],d[0xcc/4],uv);
    }
    void End() { Call(0xc04570);Check(!entity[2]); }
};
} // namespace stretchcursor

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return stretchcursor::Lines<stretchcursor::OriginalLine>(argc,argv);
}

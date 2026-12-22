#include "script_state.h"
#include "frontend_scene.h"
#include "../stretchcursorhit_fixture.h"

namespace stretchcursor {
using frontend32::Byte;
using frontend32::Word;
constexpr U self=0x18f4898;
static U display[3]{},widget;
static U __cdecl Device() { return P(display); }
static U __thiscall Width(U p,U slot) { Check(p==P(display) && !slot);return display[1]; }
static U __thiscall Height(U p,U slot) { Check(p==P(display) && !slot);return display[2]; }
static U __thiscall AsUnit(U p) { return p; }
static const char* dash;
static void __stdcall Texture(const char* path) { dash=path; }
static void __cdecl Refresh() {}
static bool __thiscall Dispatch(U p,const U* e) {
    Check(p==widget);
    Event(e[0],*reinterpret_cast<const float*>(e+2),*reinterpret_cast<const float*>(e+3),e[8],e[14]);
    return true;
}
struct OriginalHit {
    script32::State vm;
    U player[0x568/4]{},army[0x180/4]{},other=1,list[2]{P(army),P(&other)},set=2;
    U vt[4]{0,0,0,P(reinterpret_cast<void*>(AsUnit))},units[4][0x1b0/4]{};
    U screens[8]{},group[16]{},foreground[16]{};
    frontend32::Control stretch,connector,button;
    OriginalHit() {
        screens[6]=P(reinterpret_cast<void*>(Width));
        screens[7]=P(reinterpret_cast<void*>(Height));
        display[0]=P(screens);
        Word(0x18ca63c)=P(player);
        Word(P(player)+0x408)=P(list);
        Word(P(army)+0x120)=P(&set);
        Word(P(army)+0x124)=P(&set)+4;
        Word(0x18f4e14)=P(group);
        Word(0x18f4e18)=P(group+16);
        widget=button.Address();
        group[4]=widget;
        for (unsigned i=0;i<4;++i) {
            units[i][0]=P(vt);
            units[i][0x1a8/4]=i+1;
            units[i][0x180/4]=list[i&1];
        }
        Call(0x1066560);
        U binder=Call(0x10918e0);
        Check(binder==0x18f4874 && Word(0x1528298)==binder && Word(binder+20)==0xc07330);
        Metadata(reinterpret_cast<const char*>(Word(binder+4)),
                 reinterpret_cast<const char*>(Word(binder+8)),reinterpret_cast<const char*>(Word(binder+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Check(!vm.Run(query));
    }
    void Begin(HitTrial t) {
        dash="";
        std::memset(reinterpret_cast<void*>(self),0,0x108);
        Check(Call(0xc04400)==self);
        Call(0x9c5d40,{0,0,0,0,P(player)+0x4cc});
        U result[3]{};
        for (unsigned i=0;i<3;++i)
            if (t.Selection()&(1u<<i)) Call(0x9c5d70,{0,0,0,0,P(result)},{P(player)+0x4cc,P(units[i])});
        Word(P(player)+0x4c0)=t.Focus();
        units[0][0x180/4]=t.Owner()<2?list[t.Owner()]:0;
        display[1]=t.Width();
        display[2]=t.Height();
        Byte(0x151deed)=t.Restrict();
        Byte(0x18ca540)=t.Pad();
        Byte(self+4)=t.Enabled();
        Byte(self+0xdc)=t.Visible();
        Word(self+8)=stretch.Address();
        Word(self+0xd0)=connector.Address();
        stretch.data[2]=3;stretch.data[3]=3+t.CursorW();
        stretch.data[4]=5;stretch.data[5]=5+t.CursorH();
        connector.Flag(0x78)=1;
        Call(0xc075f0,{connector.Address(),1});
        Word(0x18f4e2c)=t.Foreground()?P(foreground):0;
        Byte(0x18f4e36)=t.Fading();
        Byte(P(foreground)+0x24)=t.Overlay();
        Byte(P(group)+12)=t.Group();
        group[10]=t.X()+t.Offset();group[11]=t.Y();
        Check((Call(0xc043e0,{P(group)})&255)==t.Group() && Call(0xc043f0,{P(group)})==widget);
        button.data[2]=group[10]-6;button.data[3]=group[10]+7;
        button.data[4]=t.Y()-4;button.data[5]=t.Y()+5;
        button.Flag(0x84)=t.Checked();
        button.data[0x9c/4]=0;
    }
    bool Compare(HitTrial t) {
        U a[3]{},b[3]{},out[3]{};
        auto fill=[&](U p,U mask) {
            Call(0x9ca190,{0,p});
            for (unsigned i=0;i<3;++i)
                if (mask&(1u<<i)) Call(0xa900a0,{0,0,0,0,P(out)},{p,P(units[i])});
            if (t.Expired()) Call(0xa900a0,{0,0,0,0,P(out)},{p,P(units[3])});
        };
        fill(P(a),t.A());fill(P(b),t.B());
        Expire(3);
        bool same=Call(0xc07400,{},{P(a),P(b)})&255;
        Call(0x9ca100,{0,P(a)});
        Call(0x9ca100,{0,P(b)});
        return same;
    }
    void Center() { Call(0xc05570); }
    void Position(int x,int y) { Call(0xc056f0,{self},{U(x),U(y)}); }
    void Activate() { Call(0xc06e80); }
    void Clear() { Call(0xc06ef0,{self}); }
    void Reset() { Call(0xc06f00); }
    void Switch() { Byte(0x151deed)^=1; }
    bool Set(U id) { return Call(0xc06cb0,{},{id<3?P(units[id]):0})&255; }
    void Expire(U id) {
        U& head=units[id][2];
        while (head) {
            auto link=head;
            head=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
    }
    void Record() {
        U hit=Call(0xc07330);
        Check(hit==Call(0xc073a0));
        auto* r=stretch.data;
        Trace(Call(0xc043a0),Call(0xc06e30)&255,Call(0xc04390,{self}),hit,connector.Flag(0x78),
              connector.Flag(0xd0),int(r[2]),int(r[4]),int(r[3]),int(r[5]),button.data[0x9c/4],dash);
    }
    void Lua() {
        Check(!vm.Run("out=ask()"));
        Call(0x46f8c0,{},{vm.Get(),P("out")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
    void End() {
        Call(0xc04570);
        Call(0x9c2560,{P(player)+0x4cc});
        for (auto& unit:units) Check(!unit[2]);
        Check(!vm.Top());
    }
};
} // namespace stretchcursor

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0x4332a0,reinterpret_cast<void*>(stretchcursor::Device));
    HookJump(0xb17f00,reinterpret_cast<void*>(stretchcursor::Texture));
    HookJump(0xb10f60,reinterpret_cast<void*>(stretchcursor::Refresh));
    HookJump(0xb11c10,reinterpret_cast<void*>(stretchcursor::Dispatch));
    return stretchcursor::Hits<stretchcursor::OriginalHit>(argc,argv);
}

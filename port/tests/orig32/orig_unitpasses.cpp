#include "orig32.h"
#include "../unitpasses_fixture.h"

namespace unitpasses {
struct Token {
    U key[10],lod[16],owner[9],blueprint[34],sets[28];
};
struct Ref { U ptr,control; };
static U services[15],slots[55],*renderer=slots,camera[0x564/4],resource;
static Token data[10];

static U __thiscall Resources(U) { return P(&resource); }
static void __stdcall VP(const gpg::Matrix4* matrix) { Begin(*matrix); }
static void __cdecl Lights() { Print(2u); }
static void __stdcall Team(const gpg::Vector4* color) { Color(*color); }
static void __thiscall Plane(U,U index,U on,U p,U n,U vp) {
    if (index || p || n || vp) std::abort();
    Clip(on!=0);
}
static void Trace(U* first,U* end,U animated,U* set,U lights) {
    auto id=first[0];
    if (id>=10 || end!=first+10 || set<data[id].sets || set>=data[id].sets+28) std::abort();
    Submit(id,unsigned(set-data[id].sets)/4,lights,animated&1);
}
static void __stdcall Materials(U mesh,U* first,U* end,U animated,U* set,U lights,U* shadow) {
    if (mesh!=P(&resource) || *shadow) std::abort();
    Trace(first,end,animated,set,lights);
}
static void __stdcall Depth(U* first,U* end,U animated,U* set,Ref fog) {
    if (fog.ptr || fog.control) std::abort();
    Trace(first,end,animated,set,0);
}

template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
void Install() {
    *reinterpret_cast<U*>(0x18f9760)=P(services);
    *reinterpret_cast<U*>(0x18f3238)=P(&renderer);
    *reinterpret_cast<U*>(0x1937314)=1;
    services[14]=Fn(Resources);
    slots[54]=Fn(Plane);
    HookJump(0x45fa00,(void*)VP);
    HookJump(0x45f800,(void*)Team);
    HookJump(0x9d51b0,(void*)Lights);
    HookJump(0x9ed2b0,(void*)Materials);
    HookJump(0x9ed590,(void*)Depth);
}
struct Test {
    void Draw(const Case& c) {
        U ranges[20]{};
        for (U i=0;i<c.count;++i) {
            auto& token=data[i];
            auto& g=c.entries[i];
            token.key[0]=i;
            token.key[1]=g.animated;
            token.key[2]=P(token.lod);
            token.key[4]=g.lights;
            token.key[5]=U(g.set);
            token.key[6]=g.color1;
            token.key[7]=g.color2;
            token.key[8]=g.belowAbove;
            token.lod[4]=P(token.sets);
            token.lod[5]=P(token.sets+g.setCount*4);
            token.lod[13]=P(&resource);
            token.lod[15]=P(token.owner);
            token.owner[8]=g.blueprint?P(token.blueprint):0;
            token.blueprint[31]=U(g.clip)<<24;
            token.blueprint[32]=g.after;
            ranges[2*i]=P(token.key);
            ranges[2*i+1]=P(token.key+10);
        }
        U groups[]={0,P(ranges),P(ranges+c.count*2),P(ranges+20)};
        std::memcpy(camera+0x9c/4,&c.vp,sizeof c.vp);
        Ref empty{};
        if (c.depth) Call(0x9e2770,{P(groups)},{P(camera),P(&empty),c.clip,c.mask});
        else Call(0x9e2520,{P(groups)},{P(camera),P(&empty),c.clip,c.layers,c.mask});
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    unitpasses::Install();
    return unitpasses::Run<unitpasses::Test>(argc>1?std::atoi(argv[1]):4096);
}

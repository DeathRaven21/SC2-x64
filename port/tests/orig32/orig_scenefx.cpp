#include "orig32.h"
#include "../scenefx_fixture.h"

namespace scenefx {
static U service[56],world[10],view[0xce4/4],camera[0x564/4];
static const Sample* sample;
static U& Word(U address) { return *reinterpret_cast<U*>(address); }
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
static void __cdecl Done() {}
static U __thiscall Width(U,U head) { Check(head==sample->head);return sample->width; }
static U __thiscall Height(U,U head) { Check(head==sample->head);return sample->height; }
static void __thiscall Viewport(U,U* origin,U* size,U lo,U hi) {
    View(origin[0],origin[1],size[0],size[1],lo,hi);
}
static void __thiscall Skip(U) { std::printf(" S"); }
static void __thiscall Add(U,U list) { Check(list==sample->token);std::printf(" A%u",list); }
static void __thiscall Draw(U,U cam,U underwater,int tick,U fraction) {
    Check(cam==P(camera));
    DrawCall(underwater&255,tick,fraction);
}
static void __thiscall Refract(U,U cam,int tick,U fraction,U* texture) {
    Check(cam==P(camera));
    DrawCall(false,tick,fraction,texture[0]);
}
static U* __thiscall Color(U,U* out,U head) {
    Check(head==sample->head);
    out[0]=31+head;out[1]=0;
    return out;
}
static void __thiscall Stretch(U,U color,U copy,U from,U to,U filter) {
    Check(!from && !to && !(filter&255));
    Copy(color,copy);
}
static void Install() {
    Word(0x18cd430)=P(world);
    world[4]=Fn(Add);world[5]=Fn(Draw);world[8]=Fn(Refract);world[9]=Fn(Skip);
    *reinterpret_cast<unsigned char*>(0x1937314)=1;
    Word(0x18f9760)=P(service);
    service[6]=Fn(Width);service[7]=Fn(Height);
    service[13]=Fn(Viewport);service[26]=Fn(Color);service[55]=Fn(Stretch);
    // The decal loop begins immediately after the particle receipt block.
    HookJump(0xa8a22a,reinterpret_cast<void*>(Done));
}
static void Test(const Sample& s) {
    sample=&s;
    Word(0x18c98b4)=U(s.tick);
    Word(0x18c98b0)=Bits(s.fraction);
    *reinterpret_cast<unsigned char*>(0x1526873)=s.enabled;
    view[0x190/4]=s.head;
    view[0xc90/4+2*s.head]=s.token;
    U frame[0x148/4]{};
    frame[3]=s.complete;
    if (s.list) frame[0x144/4]=s.token;
    U args[0x254/4]{};
    args[0x254/4-1]=P(frame);
    Regs regs{};
    call_orig(0xa8a1df,&regs,args,0x254/4);
    view[0xce0/4]=0;
    Call(0xa018e0,{0,0,0,0,P(view)});
    View(view[0x178/4],view[0x17c/4],view[0x180/4],view[0x184/4],0,Bits(1));
    view[0xce0/4]=P(camera);
    std::memcpy(camera+0x554/4,s.origin,8);
    std::memcpy(camera+0x55c/4,s.size,8);
    Call(0xa018e0,{0,0,0,0,P(view)});
    Check(view[0x188/4]==s.width && view[0x18c/4]==s.height);
    for (U pass:{1u,0u}) Call(0xa01800,{0,0,0,0,P(view)},{pass});
    Call(0xa00f00,{0,P(view)});
    Call(0xa01870,{0,0,0,0,P(view)});
}
} // namespace scenefx

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    scenefx::Install();
    return scenefx::Run(argc,argv,scenefx::Test);
}

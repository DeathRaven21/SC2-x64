#include "orig32.h"
#include "../scenefx_fixture.h"

namespace scenefx {
static U service[56],world[1],view[0xce4/4],camera[0x564/4];
static const Sample* sample;
static U& Word(U address) { return *reinterpret_cast<U*>(address); }
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }

static U __thiscall Width(U,U head) { Check(head==sample->head);return sample->width; }
static U __thiscall Height(U,U head) { Check(head==sample->head);return sample->height; }
static void __thiscall Viewport(U,U* origin,U* size,U lo,U hi) {
    View(origin[0],origin[1],size[0],size[1],lo,hi);
}
static U __thiscall Renderer(U) { return 99; }
static U __thiscall Sky(U self) { Check(self==P(world));return 42; }
static void __thiscall DrawSky(U self,U cam) {
    Check(self==42 && cam==P(camera));std::printf(" sky");
}
static U __cdecl Mesh() { return 33; }
static void __stdcall Submit(U cam,U shadow,U water,U layer,U mask) {
    Check(cam==P(camera) && shadow==P(view)+0xaf0);
    std::printf(" units%u,%u,%u",water&255,layer,mask);
}
static void __stdcall Skeleton(U draw) {
    Check(draw==P(view)+0x128);
    std::printf(" bones%u",Word(0x15268d0)&255);
}
template<char C> static void __stdcall Label(U draw) {
    Check(draw==P(view)+0x128);std::printf(" %c",C);
}
static void __cdecl Sounds(U draw) { Check(draw==P(view)+0x128);std::printf(" S"); }
static void Setup() {
    static U methods[3]{0,0,Fn(Sky)},session[14]{};
    world[0]=P(methods);
    session[13]=P(world);
    Word(0x18ca5c0)=P(session);
    service[1]=Fn(Renderer);
    service[6]=Fn(Width);service[7]=Fn(Height);service[13]=Fn(Viewport);
    *reinterpret_cast<unsigned char*>(0x1937314)=1;
    Word(0x18f9760)=P(service);
    HookJump(0xa121d0,reinterpret_cast<void*>(DrawSky));
    HookJump(0x9e2b20,reinterpret_cast<void*>(Mesh));
    HookJump(0x9e2520,reinterpret_cast<void*>(Submit));
    HookJump(0x9e2220,reinterpret_cast<void*>(Skeleton));
    HookJump(0x9e22b0,reinterpret_cast<void*>(Label<'B'>));
    HookJump(0x9e2330,reinterpret_cast<void*>(Label<'A'>));
    HookJump(0x9e24a0,reinterpret_cast<void*>(Label<'L'>));
    HookJump(0x5124b0,reinterpret_cast<void*>(Sounds));
    HookJump(0x9e23b0,reinterpret_cast<void*>(Label<'X'>));
}
static void Test(const Sample& s) {
    sample=&s;
    view[0x190/4]=s.head;
    view[0xce0/4]=0;
    Call(0xa018e0,{0,0,0,0,P(view)});
    Call(0xa00840,{P(view)});
    view[0xce0/4]=P(camera);
    std::memcpy(camera+0x554/4,s.origin,8);
    std::memcpy(camera+0x55c/4,s.size,8);
    Call(0xa018e0,{0,0,0,0,P(view)});
    U flags[]{0x18ca594,0x15268d0,0x18ca581,0x18ca57e,0x18ca57f,0x18ca580,0x18ca582};
    for (U i=0;i<7;++i) *reinterpret_cast<unsigned char*>(flags[i])=(trial>>i)&1;
    Call(0xa00d70,{0,0,0,0,0,P(view)});
    for (U layer=0;layer<2;++layer) Call(0xa00dd0,{P(view)},{(trial>>7)&1,layer});
    Call(0xa00e70,{P(view)});
}
} // namespace scenefx
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    scenefx::Setup();
    return scenefx::Run(argc,argv,scenefx::Test);
}

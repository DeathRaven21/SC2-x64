#include "camera_focus.h"
#include "calendar.h"
#include "debug_draw.h"
#include "joystick_host.h"
#include "../camview_fixture.h"

namespace camfocus {
static U __stdcall Millis() { return 0x461211u; }
static int __cdecl Ignore(void*) { return 0; }
static bool cinematic;
static int __stdcall NIS(U) { return cinematic; }
static U activeStick,activeDraw;
static U __cdecl GetStick() { return activeStick; }
static U __thiscall GetDraw(void*) { return activeDraw; }

void Sample(const Trial& t,terrain32::Map& heights) {
    ViewCase sample{{t}};
    joystick32::Device device;
    auto& state=device.pads[0].current;
    state.leftMotor.speed=sample.Left();
    state.rightMotor.speed=sample.Right();
    U stick[0x94/4]{},all[0x64/4]{};
    stick[0x3c/4]=P(all);
    stick[0x90/4]=1;
    activeStick=P(stick);
    debugdraw::Queue queue{};
    debugdraw::Segment segments[64]{};
    queue.lines={0,segments,segments,segments+64};
    activeDraw=P(&queue);
    Driver d(t,heights);
    U c=d.c,session=P(d.session);
    auto position=sample.Cursor();
    std::memcpy(reinterpret_cast<void*>(session+0x510),&position,12);
    d.Flag(session+0x480,sample.FirstBlock());
    d.Flag(session+0x488,sample.SecondActive());
    d.Flag(session+0x489,sample.SecondBlock());
    d.Flag(session+0x4bc,sample.ThirdActive());
    d.Flag(session+0x490,sample.ThirdBlock());
    d.Flag(session+0x4c8,sample.Allow());
    Word(0x18ca63c)=sample.Active()?session:0;
    d.Flag(P(d.army)+0x18c,sample.Defeated());
    auto length=std::strlen(sample.Name());
    std::memcpy(reinterpret_cast<void*>(c+0x5cc),sample.Name(),length+1);
    Word(c+0x5dc)=length;
    d.Flag(c+0xb54,sample.Ortho());
    d.Flag(c+0x50,sample.Mouse());
    d.Flag(c+0x10e4,sample.Destroyed());
    d.Flag(0x18ca540,sample.Controller());
    d.Flag(0x18ca547,sample.FPS());
    d.Flag(0x18ca54d,sample.Snap());
    d.Flag(0x18ca54f,sample.Focus());
    d.Flag(0x18ca550,sample.Target());
    d.Flag(0x1526a1c,sample.Fixed());
    Word(0x1526a3c)=Bits(sample.Clip());
    Word(0x1526a40)=Bits(sample.CinematicClip());
    Word(c+0xb60)=Bits(sample.Pitch());
    Word(c+0xb58)=Bits(t.lens);
    Word(c+0xb70)=Bits(sample.Range());
    Point2 pointer{sample.X(),sample.Y()};
    Call(0x9bd2c0,{0,c},{P(&pointer)});
    auto goal=t.Unit(2);
    std::memcpy(reinterpret_cast<void*>(c+0xb94),&t.point,12);
    std::memcpy(reinterpret_cast<void*>(c+0xbb4),&goal,12);
    auto event=sample.Tremor();
    Word(c+0xcd4)=Bits(1.f);
    d.Flag(c+0xcd8,true);
    Call(0x9bb100,{0,c},{P(&event)});
    cinematic=sample.NIS();

    Print(Call(0x9b9600,{0,0,0,0,P(stick)}));
    Call(0x9bfb70,{},{c});
    Print(Word(c+0xb90));
    PrintView(*d.eye);
    PrintView(*d.secondary);
    Print(state);
    Print(stick[0x60/4]);
    Print(U(queue.lines.end-segments));
    for (auto* p=segments;p!=queue.lines.end;++p) Print(*p);
    Print(Call(0x537600));
    activeStick=activeDraw=0;
}
} // namespace camfocus

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    for (unsigned f:{0x10671e0,0x10647a0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x10980f0,0x1098220,0x1088210,0x10881f0}) Call(f);
    calendar32::Prepare();
    calendar32::fileTime=116444736000000000ULL+1597283321ULL*10000000;
    SetImport(0x10c55a8,reinterpret_cast<void*>(camfocus::Millis));
    HookJump(0xefdfec,reinterpret_cast<void*>(camfocus::Ignore));
    HookJump(0x9baab0,reinterpret_cast<void*>(camfocus::NIS));
    HookJump(0x9a31b0,reinterpret_cast<void*>(camfocus::GetStick));
    HookJump(0x879430,reinterpret_cast<void*>(camfocus::GetDraw));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    Call(0x10630c0);
    bvser32::Word(0x18ca540)=0;
    bvser32::Word(0x18ca54c)=0;
    int rc=camfocus::Run<terrain32::Map>(argc,argv,camfocus::Sample);
    Call(0x1098fb0);
    FreeLibrary(dll);
    return rc;
}

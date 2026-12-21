#include "time_bar.h"
#include "../timebardraw_script.inc"

namespace bardraw {
using namespace bartest;
using floats::Bits;
struct Vec { float x,y,z; };
struct Vertex { Vec position; U color; float u,v; };
static_assert(sizeof(Vertex)==24 && sizeof(Record)==24);
constexpr U batch=101;
static U face[16];
static U* __cdecl Solid(U* out,U color) {
    out[0]=color;
    out[1]=0;
    return out;
}
static void __stdcall Set(U* texture) { floats::Print(*texture); }
static void __stdcall Quad(Vertex* a,Vertex* b,Vertex* c,Vertex* d) {
    floats::Print(*a); floats::Print(*b); floats::Print(*c); floats::Print(*d);
}
static void __stdcall Line(Vertex* a,Vertex* b) {
    floats::Print(*a); floats::Print(*b);
}
extern "C" U* __cdecl GetFace(int size,U* out,const char* name) {
    std::printf("F%d %s ",size,name);
    face[1]=2;
    face[5]=Bits(font.height);
    face[6]=Bits(font.ascent);
    face[9]=Bits(font.leading);
    *out=P(face);
    return out;
}
extern "C" U __cdecl TextWidth(const char* name) { return Bits(Measure(name)); }
extern "C" void __cdecl DrawLabel(Vec* pos,U self,const char* name,U target,Vec* u,Vec* v,U color,float limit) {
    Check(self==P(face) && target==batch);
    Text(name,*pos,*u,*v,color,limit);
}
__attribute__((naked)) static void Font() {
    __asm__ volatile("pushl 8(%esp); pushl 8(%esp); pushl %ecx; call _GetFace; addl $12,%esp; ret");
}
__attribute__((naked)) static void Width() {
    __asm__ volatile("pushl 4(%esp); call _TextWidth; addl $4,%esp; movd %eax,%xmm0; ret $4");
}
__attribute__((naked)) static void Label() {
    __asm__ volatile("pushl 28(%esp); pushl 28(%esp); pushl 28(%esp); pushl 28(%esp);"
                     "pushl 28(%esp); pushl 28(%esp); pushl 28(%esp); pushl %eax;"
                     "call _DrawLabel; addl $32,%esp; ret $28");
}
static void Clear() { Call(0x5193d0,{0,manager+16}); }
static void Add(const Record& e) { Call(0x518c40,{manager},{P(&e)}); }
static void Render(float x,float y,float w,float h,float seconds) {
    Word(0x15268dc)=Bits(seconds);
    Call(0x519de0,{},{batch,Bits(x),Bits(y),Bits(w),Bits(h)});
    Check(face[1]==1);
}
static void Start() {
    Init();
    HookJump(0x44d3d0,reinterpret_cast<void*>(Solid));
    HookJump(0x43a9d0,reinterpret_cast<void*>(Set));
    HookJump(0x43aff0,reinterpret_cast<void*>(Quad));
    HookJump(0x43b8c0,reinterpret_cast<void*>(Line));
    HookJump(0x429430,reinterpret_cast<void*>(Font));
    HookJump(0x42a660,reinterpret_cast<void*>(Width));
    HookJump(0x42a4b0,reinterpret_cast<void*>(Label));
    Call(0x1066e40);
    Check(Call64(0x519d60)==1);
}
} // namespace bardraw
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bardraw::Start();
    bardraw::Exercise(argc>1 ? std::atoi(argv[1]) : 512);
    bartest::Finish();
}

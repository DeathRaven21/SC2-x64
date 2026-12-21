#include "orig32.h"
#include <cstdarg>
#include <windows.h>
namespace matrixops {
struct Q { float w,x,y,z; };
struct Pose { Q rotation; float position[3]; };
struct Padded { Pose pose; float extra; };
}
#include "../matrixops_fixture.h"

namespace matrixops {
using U=uint32_t;
static int __cdecl Printf(char* p,size_t n,const char* fmt,va_list ap) {
    return _vsnprintf(p,n,fmt,ap);
}
struct String {
    U proxy=0;
    union { char buf[16]; char* ptr; };
    U size=0,cap=15;
    String() : buf{} {}
    ~String() { Call(0x4034a0,{0,P(this)}); }
    const char* get() const { return cap<16 ? buf : ptr; }
};
__attribute__((naked)) static void Shuffle(const V4*,V4*,const int*) {
    __asm__ volatile("pushl %esi; movl 8(%esp),%eax; movups (%eax),%xmm0;"
                     "movl 16(%esp),%esi; movl 12(%esi),%eax; movl 8(%esi),%ecx;"
                     "pushl 4(%esi); pushl (%esi); movl $0x5218e0,%edx; call *%edx;"
                     "addl $8,%esp; movl 12(%esp),%eax; movups %xmm0,(%eax); popl %esi; ret");
}
__attribute__((naked)) static U SelectLane(const V4*,int) {
    __asm__ volatile("movl 4(%esp),%edx; movups (%edx),%xmm0; movl 8(%esp),%eax;"
                     "movl $0x521930,%edx; call *%edx; movd %xmm0,%eax; ret");
}
void Test(const Input& t) {
    M m;
    Call(0x51fa70,{P(&t.b),P(&t.a)},{P(&m)});
    Print(m);
    m=t.mode==1 ? t.a : t.b;
    Call(0x51faa0,{t.mode==2 ? P(&m) : P(&t.b),t.mode==1 ? P(&m) : P(&t.a)},{P(&m)});
    Print(m);
    m=t.a;
    Call(0x51ffd0+0x30*t.mode,{P(&m)});
    Print(m);
    Call(0x520120,{P(&t.axis),P(&m)},{Bits(t.fov)});
    Print(m);
    Call(0x520160,{P(&t.parent.rotation),P(&m)});
    Print(m);
    Print(float(CallF(0x5214c0,{},{Bits(t.fov)})));
    Print(float(CallF(0x520d50,{},{Bits(t.fov)})));
    Regs r{P(&m)};
    r.xmm1=Bits(t.nearZ); r.xmm3=Bits(t.farZ);
    Call(0x520d70,r,{Bits(t.fov),Bits(t.aspect)});
    Print(m);
    auto& v=t.b.row[1];
    r.xmm1=Bits(v[1]); r.xmm5=Bits(v[0]);
    Call(0x520f00,r,{Bits(v[3]),Bits(v[2]),Bits(t.nearZ),Bits(t.farZ)});
    Print(m);
    V4 rows[4],swizzle;
    std::memcpy(rows,&t.a,sizeof rows);
    rows[0].x=floats::FromBits(0x7f800021);
    Call(t.mode ? 0x521640 : 0x521750,{0,P(rows+3),P(rows+2),0,P(rows+1),P(rows)},{P(&m)});
    Print(m);
    Shuffle(&rows[2],&swizzle,t.lane);
    Print(swizzle);
    Print(SelectLane(&rows[2],t.lane[0]));
    Padded a{t.parent,4},b{t.child,5};
    Print(Call(0x521c50,{P(&a),P(&b)})&255);
    Pose out;
    Call(0x521c90,{0,P(&b),P(&a)},{P(&out)});
    Print(out);
    gpg::Matrix3 axes;
    Call(0x51de30,{P(&axes),P(&a)});
    String s[6];
    Call(0x51e740,{P(a.pose.position),P(&s[0])});
    Call(0x51e780,{P(&rows[1]),P(&s[1])});
    Call(0x51e7c0,{0,P(&a),P(&s[2])});
    Call(0x51e880,{P(a.pose.position),P(&s[3])});
    Call(0x51e8c0,{0,P(&axes)},{P(&s[4])});
    Call(0x521b80,{0,P(&s[5])},{P(&a)});
    std::printf("%s %s %s %s %s %s",s[0].get(),s[1].get(),s[2].get(),s[3].get(),s[4].get(),s[5].get());
}
} // namespace matrixops

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xf21edc,reinterpret_cast<void*>(matrixops::Printf));
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) return 3;
    const char* names[]{"D3DXMatrixMultiply","D3DXMatrixInverse","D3DXMatrixRotationAxis",
                        "D3DXMatrixRotationQuaternion"};
    unsigned index=0;
    for (unsigned slot:{0x10c5a64,0x10c5a78,0x10c5a50,0x10c5a7c}) {
        auto proc=GetProcAddress(dll,names[index++]);
        if (!proc) return 4;
        SetImport(slot,reinterpret_cast<void*>(proc));
    }
    auto rc=matrixops::Run(argc>1 ? std::atoi(argv[1]) : 2048);
    FreeLibrary(dll);
    return rc;
}

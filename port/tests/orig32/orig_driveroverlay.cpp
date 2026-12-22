#include "client32.h"
#include "bvser.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../driveroverlay_fixture.h"

namespace driveroverlay {
using clients::W;
using clients::Byte;
using floats::Bits;
struct Vec { float x,y,z; };
struct Vertex { Vec position; U color; float u,v; };
static_assert(sizeof(Vertex)==24);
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

static float __thiscall Latency(U p) { return Ping(W(p+32)); }
struct Original : clients::Host {
    using Host::Host;
    U memory[0x1f0/4]{},driver=P(memory);
    void Add(const std::string& name,U i) {
        U client=Call(0x5de180,{0,m},{P(name.c_str()),i,42+i,100+i});
        Check(client==C(i));
    }
    void Clock() {
        Byte(m+0x480)=1;
        *reinterpret_cast<std::int64_t*>(m+0x18518)=clients::ticks-(trial%509)*7;
    }
    void Push(float value) { Call(0x4aec80,{0,driver+0x170,0,0,0,0,Bits(value)}); }
    void State(U next,U issued,U queued,U a,U b,U c,int speed) {
        W(driver)=0x13808a4;
        W(driver+8)=m;
        W(driver+0x20)=next;
        W(driver+0x24)=issued;
        W(driver+0xb8)=queued;
        W(driver+0x1e0)=a;
        W(driver+0x1e4)=b;
        W(driver+0x1e8)=c;
        W(driver+0x1ec)=U(speed);
    }
    void Draw(float x,float y,float ax,float ay) {
        Call(0x86c8e0,{0,driver},{batch});
        Check(face[1]==1);
        Call(0x86ccc0,{0,driver},{batch,Bits(x),Bits(y),Bits(ax),Bits(ay)});
        Check(face[1]==1 && !W(driver+0x30));
    }
};
// Exercise the separately emitted vector forms used by the column table.
static void CheckColumns() {
    using Cell=stats32::Text;
    using Column=stats32::Vector<Cell>;
    using Table=stats32::Vector<Column>;
    for (U n:{0u,1u,7u,23u}) {
        stats32::Vector<float> widths{};
        Check(Call(0x86e2c0,{P(&widths),0,0,0,n})==P(&widths));
        if (n) Check(widths.end==widths.begin+n && widths.end==widths.cap);
        else Check(!widths.begin && !widths.end && !widths.cap);
        for (auto* p=widths.begin;p!=widths.end;++p) Check(!*p);
        if (widths.begin) Call(0xbbc8a0,{},{P(widths.begin)});

        Table table{};
        Check(Call(0x86e920,{0,n,0,0,P(&table)})==P(&table));
        if (n) Check(table.end==table.begin+n && table.end==table.cap);
        else Check(!table.begin && !table.end && !table.cap);
        for (U i=0;i<n;++i) {
            Check(Call(0x86e9c0,{i,P(&table)})==P(table.begin+i));
            Check(!table.begin[i].begin && !table.begin[i].end);
        }
        Call(n%2?0x86e970:0x86f490,{0,0,0,0,P(&table)});
        Check(!table.begin && !table.end && !table.cap);
    }

    Cell value{};
    const char* title="sample that uses a heap string";
    value.capacity=15;
    Call(0x405770,{0,P(&value)},{P(title),U(std::strlen(title))});
    Column source{0,&value,&value+1,&value+1},copies[2]{};
    Call(0x870660,{0,P(&source)},{P(copies)});
    Call(0x870870,{0,P(&source)},{P(copies+1)});
    for (auto& copy:copies) {
        Check(copy.begin!=&value && copy.end==copy.begin+1);
        Check(copy.begin->heap!=value.heap && !std::strcmp(copy.begin->c_str(),title));
    }
    Call(0x8706b0,{0,0,0,0,P(copies)});
    Call(0x870000,{0,P(copies+2)},{P(copies+1)});
    for (auto& copy:copies) Check(!copy.begin && !copy.end && !copy.cap);
    Call(0x4034a0,{0,P(&value)});

    Call(0x86f960);
    Call(0x86fb10);
    vector32::Cleanup(0x86f400,{0x86f471});
    vector32::Cleanup(0x8703f0,{0x870448});
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x86fb30);
    Check(vector32::captured);
}
static void Start() {
    bvser32::Redirect();
    clients::Init();
    W(0x18e4ce4)=W(0x18ccae4)=0x7fc00000;
    W(0x193d3cc)=1;
    HookJump(0x5db3f0,reinterpret_cast<void*>(Latency));
    HookJump(0x44d3d0,reinterpret_cast<void*>(Solid));
    HookJump(0x43a9d0,reinterpret_cast<void*>(Set));
    HookJump(0x43aff0,reinterpret_cast<void*>(Quad));
    HookJump(0x43b8c0,reinterpret_cast<void*>(Line));
    HookJump(0x429430,reinterpret_cast<void*>(Font));
    HookJump(0x42a660,reinterpret_cast<void*>(Width));
    HookJump(0x42a4b0,reinterpret_cast<void*>(Label));
}
} // namespace driveroverlay
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    driveroverlay::Start();
    int rc=driveroverlay::Exercise<driveroverlay::Original>(argc,argv);
    driveroverlay::CheckColumns();
    return rc;
}

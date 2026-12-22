#include "bvser.h"
#include "../bandwidth_fixture.h"

namespace bandwidth {
using floats::Bits;
static U& Word(U address) { return *reinterpret_cast<U*>(address); }
static const Trial* trial;
static U clients,connection,counts[3]{0,1,1},face[16];
constexpr U batch=101;

static int __stdcall Counter(int64_t* out) { *out=now; return 1; }
static int __stdcall Frequency(int64_t* out) { *out=frequency; return 1; }
static U __thiscall ClientManager(void*) { return trial->manager?clients:0; }
static U* __thiscall Connector(void*,U* out) {
    out[0]=connection;
    out[1]=P(counts);
    ++counts[2];
    return out;
}

struct Entry { U direction,pad; uint64_t time; int bytes; U tail; };
struct Snapshot { U tag; Entry *first,*last,*end; uint64_t begin,stop; };
static_assert(sizeof(Entry)==24 && sizeof(Snapshot)==32);
static Snapshot* __thiscall Stats(void* self,Snapshot* out,int duration) {
    U channel=P(self)==connection;
    auto n=trial->Count(channel);
    out->tag=0;
    out->first=out->last=n?reinterpret_cast<Entry*>(Call(0xefe00e,{},{n*sizeof(Entry)})):nullptr;
    out->stop=trial->End(channel);
    out->begin=out->stop-duration*1000;
    trial->Stats(channel,duration,[&](U d,uint64_t at,int size){ *out->last++={d,0,at,size,0}; });
    out->end=out->last;
    return out;
}
struct Vertex { U words[6]; };
struct Point { float x,y; };
static U* __cdecl Solid(U* out,U color) {
    out[0]=color;
    out[1]=0;
    return out;
}
static void __stdcall Set(U* texture) { Print(*texture); }
static void __stdcall Quad(Vertex* a,Vertex* b,Vertex* c,Vertex* d) {
    Print(*a); Print(*b); Print(*c); Print(*d);
}
static void __stdcall Line(Vertex* a,Vertex* b) { Print(*a); Print(*b); }
extern "C" U* __cdecl GraphFace(int size,U* out,const char* name) {
    std::printf("F%d %s ",size,name);
    face[1]=2;
    face[6]=Bits(trial->ascent);
    face[7]=Bits(trial->descent);
    *out=P(face);
    return out;
}
extern "C" U __cdecl GraphMeasure(const char* text) {
    Check(!std::strcmp(text,"10000"));
    return Bits(trial->measure);
}
extern "C" void __cdecl GraphLabel(Point* pos,U self,const char* text,U target,U color) {
    Check(self==P(face) && target==batch);
    std::printf("[%s] ",text);
    Print(*pos); Print(color);
}
__attribute__((naked)) static void Font() {
    __asm__ volatile("pushl 8(%esp); pushl 8(%esp); pushl %ecx; call _GraphFace; addl $12,%esp; ret");
}
__attribute__((naked)) static void Width() {
    __asm__ volatile("pushl 4(%esp); call _GraphMeasure; addl $4,%esp; movd %eax,%xmm0; ret $4");
}
__attribute__((naked)) static void Label() {
    __asm__ volatile("pushl 16(%esp); pushl 16(%esp); pushl 16(%esp); pushl 16(%esp); pushl %eax;"
                     "call _GraphLabel; addl $20,%esp; ret $16");
}
template<class F> U Fn(F fn) { return P(reinterpret_cast<void*>(fn)); }
struct Original {
    U driverSlots[4]{},driver=P(driverSlots);
    U managerSlots[24]{},manager=P(managerSlots);
    U connSlots[18]{},conn=P(connSlots);
    Original() {
        driverSlots[3]=Fn(ClientManager);
        managerSlots[5]=Fn(Connector);
        managerSlots[23]=connSlots[17]=Fn(Stats);
        clients=P(&manager);
        connection=P(&conn);
        HookJump(0xf21edc,reinterpret_cast<void*>(bvser32::Print));
        SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
        SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
        HookJump(0x44d3d0,reinterpret_cast<void*>(Solid));
        HookJump(0x43a9d0,reinterpret_cast<void*>(Set));
        HookJump(0x43aff0,reinterpret_cast<void*>(Quad));
        HookJump(0x43b8c0,reinterpret_cast<void*>(Line));
        HookJump(0x429430,reinterpret_cast<void*>(Font));
        HookJump(0x42a660,reinterpret_cast<void*>(Width));
        HookJump(0x42a5c0,reinterpret_cast<void*>(Label));
        Call(0x1088ba0);
        Check(Word(0x15268f0)==1024);
        for (U n:{0u,8u}) {
            U first=n?Call(0xefe00e,{},{n}):0;
            U rates[]{0,first,first+n,first+n};
            Call(0x9f7a40,{0,0,0,0,P(rates)});
            Check(!rates[1] && !rates[2] && !rates[3]);
        }
    }
    void Draw(const Trial& s) {
        trial=&s;
        counts[1]=s.live;
        Word(0x18f0698)=s.driver?P(&driver):0;
        Word(0x15268e8)=Bits(s.seconds);
        Word(0x15268ec)=Bits(s.kernel);
        face[1]=1;
        Call(0x9f6f00,{},{batch,U(s.x),U(s.y),U(s.width),U(s.height)});
        Check(face[1]==1 && counts[1]==s.live && counts[2]==1);
        Print(Word(0x15268f0)); Print(*reinterpret_cast<int64_t*>(0x18ed490));
    }
};
} // namespace bandwidth
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return bandwidth::Run<bandwidth::Original>(argc,argv);
}

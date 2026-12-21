#include "vision.h"
#include "engine_stats.h"
#include "../visionpass_fixture.h"

namespace visionpass {
using stats32::Text;
using stats32::Vector;
struct Control { U* table; U strong,weak,id; };
struct Buffer { U* table; U id,format; Control control; };
struct Ref { void* value; Control* control; };
static Buffer buffers[19]{};
static U vtable[57],services[34],locks[4],disposal[3],depth[3],stats[40];
static U renderer=P(vtable),nullDepth=P(depth),shaders;
template<class Fn> U Address(Fn f) { return P(reinterpret_cast<void*>(f)); }

static Ref* New(Ref* out,U id,U type,U usage,U count,U stride) {
    Create(id,type,usage,count,stride);
    auto& b=buffers[id];
    Check(!b.control.weak);
    b={locks,id,type,{disposal,1,1,id}};
    *out={&b,&b.control};
    return out;
}
static void __thiscall Drop(Control* p) {
    Check(!p->strong && p->weak==1);
    Release(p->id);
}
static void __thiscall Free(Control* p) { Check(!p->strong && !p->weak); }
static U Consume(Ref r) {
    Check(r.control && r.control->strong==2 && r.value==buffers+r.control->id);
    --r.control->strong;
    return r.control->id;
}
static U __thiscall Thread(void*) { return 1; }
static Ref* __thiscall FormatOf(void*,Ref* out,U type) { return New(out,Format,type,0,0,0); }
static Ref* __thiscall Vertices(void*,Ref* out,U* c) {
    Check(!(c[5]&255));
    return New(out,c[1]==2 ? U(Disk) : Slot+slot++,c[1],c[2],c[3],c[4]);
}
static Ref* __thiscall Indices(void*,Ref* out,U* c) {
    Check(!(c[4]&255));
    return New(out,Index,c[1],c[3],c[2],0);
}
static void* __thiscall Map(Buffer* b,U offset,U bytes,U flags) { return Lock(b->id,offset,bytes,flags); }
static void __thiscall Unmap(Buffer* b) { Unlock(b->id); }
static U __thiscall Library(void*) { return P(&shaders); }
static int __stdcall Compile(U lib,Text* path,Text* name,Vector<U>* defs,
                             Text* state,U type,U a,U b) {
    Check(lib==P(&shaders) && defs->begin==defs->end);
    return Program(path->c_str(),name->c_str(),state->c_str(),type,a&255,b&255);
}
static Ref* __thiscall GetDepth(void*,Ref* out) { *out={&nullDepth,nullptr};return out; }
static Ref* __thiscall Empty(void*,Ref* out) { *out={};return out; }
static void __thiscall ClearTextures(void*) { Record({105}); }
static void __thiscall Bind(void*,U* c) {
    Check(!c[4] && !c[8]); Record({106,c[10],c[11]});
}
static void __thiscall Clear(void*,U c,U d,U s,U argb,U depthBits,U stencil) {
    Record({107,c&255,d&255,s&255,argb,depthBits,stencil});
}
static U __thiscall Layout(void*,Ref r) { Record({108,buffers[Consume(r)].format});return 1; }
static void __thiscall SetIndex(void*,Ref r) { Record({109,Consume(r)}); }
static void __thiscall SetVertex(void*,U stream,Ref r,U freq,U start) {
    Record({110,stream,Consume(r),freq,start});
}
static void __stdcall Apply(U lib,U id) { Check(lib==P(&shaders));Record({111,id}); }
static void __thiscall DrawIndexed(void*,U* d) { Draw(d[1],d[2],d[3],d[4],d[5],d[6]); }
static void Install() {
    *reinterpret_cast<U*>(0x18f3238)=P(&renderer);
    *reinterpret_cast<U*>(0x18f953c)=P(stats);
    *reinterpret_cast<U*>(0x1937314)=1;
    *reinterpret_cast<U*>(0x18f9760)=P(services);
    services[15]=Address(Library); services[33]=Address(GetDepth);
    depth[2]=Address(Empty);
    disposal[1]=Address(Drop); disposal[2]=Address(Free);
    locks[2]=Address(Map); locks[3]=Address(Unmap);
    vtable[2]=Address(Thread); vtable[14]=Address(FormatOf);
    vtable[15]=Address(Vertices); vtable[16]=Address(Indices);
    vtable[40]=Address(Bind); vtable[42]=Address(Clear); vtable[43]=Address(ClearTextures);
    vtable[46]=Address(Layout); vtable[47]=Address(SetVertex);
    vtable[48]=Address(SetIndex); vtable[56]=Address(DrawIndexed);
    HookJump(0x460900,reinterpret_cast<void*>(Compile));
    HookJump(0x4612a0,reinterpret_cast<void*>(Apply));
}

struct Original {
    using Point=visiontest::Original::Point;
    visiontest::Original db;
    U self[43]{},session[0x404/4]{};
    Original(float w,float h,U i) : db(w,h,i) {
        Check(Call(0xa1cb80,{},{P(self)})==P(self));
        session[0x400/4]=P(db.Root());
        using Circle=visiontest::Original::Circle;
        struct Storage { Circle* begin; Circle* end; Circle* cap; Circle* original; Circle data[250]; } v{};
        Call(0xa1d920,{P(&v)});
        Check(v.begin==v.data && v.cap==v.data+250 && v.original==v.data);
        Circle records[251]{};
        Call(0xa1c530,{P(&v)},{P(v.begin),P(records),P(records+(i&1 ? 251 : 249))});
        Record({U(v.end-v.begin),U(v.begin==v.data)});
        Call(0xa1d940,{0,0,0,0,P(&v)});
        Record({U(v.end-v.begin),U(v.begin==v.data),U(v.cap-v.begin)});
    }
    ~Original() {
        if (db.serial&1) Call(0xa1cbf0,{0,P(self)},{0});
        else Call(0xa1cc10,{0,P(self)});
        db.Clear();
    }
    void Add(U i,Point a,Point b,float radius,bool allied) {
        db.Create(i,a,b);
        db.Move(i,a,b,radius,allied);
    }
    void Initialize() { Call(0xa1cd10,{0,P(self)}); }
    void Reset() { Call(0xa1d320,{},{P(self)}); }
    void Draw(float t,float shrink,float feather) {
        *reinterpret_cast<float*>(0x18c98b0)=t;
        *reinterpret_cast<float*>(0x15268c0)=shrink;
        *reinterpret_cast<float*>(0x15268bc)=feather;
        Ref target{};
        Call(0xa1d430,{0,0,0,0,P(self)},{P(session),P(&target)});
        Check(self[9]==cursor);
    }
};
} // namespace visionpass
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    visionpass::Install();
    visionpass::Run<visionpass::Original>(argc,argv);
}

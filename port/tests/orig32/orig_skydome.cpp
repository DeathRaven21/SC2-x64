#include "bvser.h"
#include "engine_stats.h"
#include "../skydome_fixture.h"

namespace skydome {
using stats32::Text;
using stats32::Vector;
struct Ref { void* p; U* control; };
struct BindingData { Vector<U>* stages; U* sampler; };
static U table[57],*renderer=table,service[16],pool[11],*resources=pool,programs;
static U buffer[4],sheet[7],*surface=sheet,sampler;
static Vector<U> slots;
struct Token { U* methods; U kind; };
static Token tokens[]={{buffer,0},{buffer,1},{buffer,2}};
static void* __thiscall Map(Token* t,U start,U count,U flags) {
    Lock(t->kind,start,count,flags);
    return t->kind==1 ? vertices:indices;
}
static void __thiscall Unmap(Token* t) { Unlock(t->kind); }
static Ref* __thiscall GetFormat(void*,Ref* out,U type) {
    Format(type);
    *out={tokens,nullptr};
    return out;
}
static Ref* __thiscall CreateVB(void*,Ref* out,U* c) {
    Check(c[1]==1 && c[2]==1 && c[3]==8 && c[4]==12 && !(c[5]&255));
    *out={tokens+1,nullptr};
    return out;
}
static Ref* __thiscall CreateIB(void*,Ref* out,U* c) {
    Check(c[1]==1 && c[2]==36 && c[3]==1 && !(c[4]&255));
    *out={tokens+2,nullptr};
    return out;
}
static void __thiscall UseLayout(void*,Ref f) { Check(f.p==tokens); Layout(); }
static void __thiscall UseVB(void*,U stream,Ref v,U frequency,U start) {
    Check(v.p==tokens+1 && !stream && frequency==1 && !start);
    Print(9u);
}
static void __thiscall UseIB(void*,Ref i) { Check(i.p==tokens+2); Print(8u); }
static void __thiscall Indexed(void*,U* c) { Draw(c[1],c[2],c[3],c[4],c[5],c[6]); }
static U __thiscall Resources(void*) { return P(&resources); }
static U __thiscall Library(void*) { return P(&programs); }
static Ref* __thiscall Request(void*,Ref* out,const char* path,U watcher,U fallback) {
    Check(watcher);
    Texture(path,fallback&255);
    *out={&surface,nullptr};
    return out;
}
static Ref* __thiscall Resolve(void*,Ref* out) {
    Print(7u);
    *out={serial%7 ? &surface:nullptr,nullptr};
    return out;
}
static void __thiscall SetTexture(void*,U stage) { Print(6u); Print(stage); }
static void __thiscall Clear(void*,U stage) { Print(10u); Print(stage); }
static int __stdcall Program(U lib,Text* file,Text* technique,Vector<U>* d,Text* state,U type,U a,U b) {
    Check(lib==P(&programs) && d->begin==d->end);
    Compile(file->c_str(),technique->c_str(),state->c_str(),type,a&255,b&255);
    return 13;
}
static BindingData* __thiscall GetBinding(void* id,U lib,BindingData* out,Text* name,Text* s) {
    Check(lib==P(&programs));
    Binding(P(id),name->c_str(),s->c_str());
    slots={0,stages,stages+serial%4,stages+3};
    *out={&slots,&sampler};
    return out;
}
static void __stdcall SetSampler(U stage,const U* s) {
    Check(s==&sampler);
    Print(11u); Print(stage);
}
static void __stdcall Apply(U lib,int id) { Check(lib==P(&programs)); Print(12u); Print(U(id)); }
static void __stdcall Projection(const Matrix4* m) { Print(*m); }
template<class F> U Address(F f) { return P(reinterpret_cast<void*>(f)); }
void Prepare() {
    bvser32::Redirect();
    bvser32::Word(0x18f9760)=P(service);
    bvser32::Word(0x18f3238)=P(&renderer);
    *reinterpret_cast<unsigned char*>(0x1937314)=1;
    service[14]=Address(Resources);
    service[15]=Address(Library);
    pool[10]=Address(Request);
    sheet[5]=Address(Resolve);
    sheet[6]=Address(SetTexture);
    buffer[2]=Address(Map);
    buffer[3]=Address(Unmap);
    table[14]=Address(GetFormat);
    table[15]=Address(CreateVB);
    table[16]=Address(CreateIB);
    table[44]=Address(Clear);
    table[46]=Address(UseLayout);
    table[47]=Address(UseVB);
    table[48]=Address(UseIB);
    table[56]=Address(Indexed);
    HookJump(0x460900,reinterpret_cast<void*>(Program));
    HookJump(0x460f20,reinterpret_cast<void*>(GetBinding));
    HookJump(0x4612a0,reinterpret_cast<void*>(Apply));
    HookJump(0x4613e0,reinterpret_cast<void*>(SetSampler));
    HookJump(0x45fa00,reinterpret_cast<void*>(Projection));
}
struct Test {
    U storage[0x8c/4]{};
    U* object=storage;
    Test() {
        if (serial&1) {
            object=reinterpret_cast<U*>(Call(0xefe00e,{},{sizeof storage}));
            std::memset(object,0,sizeof storage);
        }
        Call(0xa11f50,{},{P(object)});
    }
    ~Test() {
        U address=P(object);
        Check(Call(0xa11ff0,{0,address},{serial&1})==address);
    }
    void Bounds(const AxisAlignedBox& box,float y) {
        Call(0xa12170,{0,0,0,0,P(object),P(&box)},{floats::Bits(y)});
    }
    void Change(const std::string& path) {
        Text text{};
        text.heap=const_cast<char*>(path.data());
        text.size=text.capacity=path.size();
        Call(0xa121b0,{0,0,0,0,P(object)},{P(&text)});
    }
    void Invalidate() { Call(0xa123f0,{0,P(object)},{0}); }
    void Release() { Call(0xa123b0,{0,0,0,0,P(object)}); }
    void DrawView(const Matrix4& m) {
        U camera[0x100/4]{};
        std::memcpy(camera+0x9c/4,&m,sizeof m);
        Call(0xa121d0,{0,P(object)},{P(camera)});
    }
};
} // namespace skydome

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skydome::Prepare();
    return skydome::Run<skydome::Test>(argc>1?std::atoi(argv[1]):512);
}

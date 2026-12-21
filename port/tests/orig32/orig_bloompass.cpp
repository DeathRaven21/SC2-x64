#include "shader_library.h"
#include "../bloompass_fixture.h"

namespace bloomtest {
using floats::Bits;
struct Ref { U token,control; };
struct Vector { U proxy,*begin,*end,*size; };
static U services[39],slots[46],*renderer=slots,stage[7],*head=stage;
static U post[0x398/4],library,surface,quad,texture[12][2],desc[3],*color;
static Vector bindings[6];
static U indices[6];
static const Case* current;
static bool star;

static U __thiscall GetLibrary(U) { return P(&library); }
static U __thiscall Width(U,U) { return current->w; }
static U __thiscall Height(U,U) { return current->h; }
static Ref* __thiscall GetHead(U,Ref* out) { *out={P(&head),0}; return out; }
static Ref* __thiscall GetDepth(U,Ref* out) { *out={P(&surface),0}; return out; }
static Ref* __thiscall Color(U,Ref* out) { *out={P(texture),0}; return out; }
static U __thiscall Describe(U) { return P(desc); }
static void __thiscall Bind(U self,U slot) { Texture(reinterpret_cast<U*>(self)[1],slot); }
static void __stdcall State(U slot,U state) {
    if (slot!=state) std::abort();
    Sampler(slot);
}
static void __thiscall ClearBindings(U) { Reset(); }
static void __thiscall Output(U,U* target) {
    if (target[8]!=P(&surface)) std::abort();
    Target(reinterpret_cast<U*>(target[4])[1]);
}
static void __thiscall Restore(U,U head,U a,U b,float c,U d) {
    if (head || a || b || c!=1 || d) std::abort();
    Target(11);
}
static void __thiscall GetViewport(U,U* v) { v[2]=current->w;v[3]=current->h; }
static void __thiscall SetViewport(U,U* v) {
    if (v[0] || v[1] || v[4] || v[5]!=Bits(1.f)) std::abort();
    Viewport(v[2],v[3]);
}
static void __thiscall ClearTarget(U,U c,U d,U s,U color,float z,U mask) {
    if (!c || d || s || color || z!=1 || mask) std::abort();
    Clear();
}
static void __thiscall Draw(U,U* vertex,U* args) {
    if (vertex[0]!=P(&quad) || vertex[1] || vertex[2] || vertex[3]!=3 || *args!=5) std::abort();
    Quad();
}
static void __stdcall SetProgram(U lib,U id) {
    if (lib!=P(&library)) std::abort();
    Program(id);
    star=id==4 || id==5;
}
extern "C" void __cdecl BloomPair(float* v,U semantic) {
    if (semantic==0x1527b90) Pair(0,v[0],v[1]);
    else if (semantic==0x1527c68) Pair(1,v[0],v[1]);
    else if (semantic==0x1527c70) Pair(2,v[0],v[1]);
    else std::abort();
}
__attribute__((naked)) static void PairConstant() {
    __asm__("pushl 4(%esp); pushl %eax; call _BloomPair; addl $8, %esp; retl $4");
}
static void __stdcall VectorConstant(Vector4* p) { Print(*p); }
static void __stdcall Taps(Vector4* p,U n) { Samples(p,n,star); }
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
static U& Word(U a) { return *reinterpret_cast<U*>(a); }
static U lookup[11],*resources=lookup,volumes[6],*sheet=volumes;
static U __thiscall Resources(U) { return P(&resources); }
static Ref* __thiscall Load(U,Ref* out,const char* path,U watcher,U fallback) {
    if (watcher!=P(post) || !(fallback&255)) std::abort();
    std::printf("Lookup %s\n",path);
    *out={std::strcmp(path,"miss")?P(&sheet):0,0};
    return out;
}
static Ref* __thiscall Volume(U,Ref* out) { *out={P(texture[2]),0}; return out; }
static U created=0,compiled=0;
static Ref* __thiscall Allocate(U,Ref* out,U* info) {
    if (created>=6) std::abort();
    unsigned index=created++;
    std::printf("Target %u %u %u\n",info[1],info[2],info[3]);
    *out={P(texture[index<4?5+index:14-index]),0};
    return out;
}
static void __stdcall CreateQuad(U* slot) { *slot=P(&quad); }
static int __stdcall Compile(U lib,sh32::Text* path,sh32::Text* name,
                              sh32::Vector<sh32::Define>* defs,sh32::Text* state,U flags,U opt,U global) {
    if (lib!=P(&library)) std::abort();
    std::printf("Program %s %s %s %u %u %u",path->c_str(),name->c_str(),state->c_str(),flags,opt,global);
    for (auto p=defs->begin;p!=defs->end;++p) std::printf(" %s=%s",p->key.c_str(),p->value.c_str());
    std::puts("");
    return compiled++;
}
static U* __thiscall Binding(U id,U lib,U* out,sh32::Text* name,sh32::Text* sampler) {
    if (lib!=P(&library)) std::abort();
    std::printf("Bind %u %s %s\n",id,name->c_str(),sampler->c_str());
    out[0]=P(bindings);
    out[1]=0;
    return out;
}
static void Install() {
    bvser32::Redirect();
    HookJump(0xf05a6b,(void*)&_stricmp);
    HookJump(0x9fd9e0,(void*)CreateQuad);
    HookJump(0x460900,(void*)Compile);
    HookJump(0x460f20,(void*)Binding);
    slots[11]=Fn(Allocate);
    Word(0x1937314)=1;
    Word(0x18f9760)=P(services);
    Word(0x18f3238)=P(&renderer);
    services[6]=Fn(Width); services[7]=Fn(Height);
    services[15]=Fn(GetLibrary); services[20]=Fn(Draw);
    services[33]=Fn(GetHead); services[38]=Fn(Restore);
    slots[38]=Fn(SetViewport); slots[39]=Fn(GetViewport);
    slots[40]=Fn(Output); slots[42]=Fn(ClearTarget); slots[43]=Fn(ClearBindings);
    stage[1]=Fn(Describe); stage[2]=Fn(Bind); stage[6]=Fn(Bind);
    static U headTable[3]={0,0,Fn(GetDepth)};
    static U sourceTable[3]={0,0,Fn(Color)};
    head=headTable;
    color=sourceTable;
    HookJump(0x45f570,(void*)PairConstant);
    HookJump(0x45f760,(void*)VectorConstant);
    HookJump(0x45f8a0,(void*)Taps);
    HookJump(0x4612a0,(void*)SetProgram);
    HookJump(0x4613e0,(void*)State);
    for (U j=0;j<12;++j) { texture[j][0]=P(stage); texture[j][1]=j; }
    for (U j=0;j<6;++j) {
        if (j<3) post[(0x200+j*8)/4]=P(texture[2+j]);
        indices[j]=j;
        bindings[j]={0,indices+j,indices+j+1,indices+j+1};
    }
    services[14]=Fn(Resources);
    lookup[10]=Fn(Load);
    volumes[5]=Fn(Volume);
    Case c{};
    c.w=1281; c.h=721;
    current=&c;
    Call(0x9f7b70,{0,0},{P(post)});
    if (created!=6 || compiled!=8 || post[0x64/4]!=P(&quad)) std::abort();
    for (U i=0;i<24;++i) Print(reinterpret_cast<Vector4*>(post+0x218/4)[i]);
    std::puts("");
    for (unsigned i=0;i<3;++i)
        stats32::Init(*reinterpret_cast<sh32::Text*>(post+(0x1ac+28*i)/4),"");
    Configure([](const char* a,const char* b,const char* c) {
        sh32::Temp one(a),two(b),three(c);
        Call(0x9f9960,{0,0,0,0,0,P(post)},{one.Get(),two.Get(),three.Get()});
    });
    for (unsigned i=0;i<3;++i) {
        stats32::Take(*reinterpret_cast<sh32::Text*>(post+(0x1ac+28*i)/4));
        post[(0x200+i*8)/4]=P(texture[2+i]);
    }
    current=nullptr;
    // Draw with all stage lists populated to expose binding choices even
    // for a shader whose compiled variant might omit one of the resources.
    for (U j=0;j<10;++j) post[0x8c/4+2*j]=P(bindings);
    post[0xd4/4]=P(bindings+1); post[0xd8/4]=1;
    for (U j=0;j<4;++j) {
        U* correction=&post[(0xdc+0x34*j)/4];
        correction[0]=8+j;
        for (U i=0;i<6;++i) {
            correction[1+2*i]=P(bindings+i);
            correction[2+2*i]=i;
        }
    }
}
struct Test {
    void Step(const Case& c) {
        current=&c;
        star=false;
        desc[1]=c.w; desc[2]=c.h;
        post[8]=c.w/2;post[9]=c.h/2;
        post[10]=c.w/4;post[11]=c.h/4;
        auto flag=[&](U n){return (c.flags>>n)&1;};
        *reinterpret_cast<unsigned char*>(0x15268b4)=flag(4);
        *reinterpret_cast<unsigned char*>(0x15268d2)=flag(5);
        *reinterpret_cast<unsigned char*>(0x15268b3)=flag(6);
        *reinterpret_cast<unsigned char*>(0x15268d3)=flag(7);
        Ref source{P(&color),0},depth{P(texture[1]),0};
        Call(0xa01ab0,{0,0,0,0,0,0,0,0,Bits(c.nearOffset)},
             {Bits(c.distance),Bits(c.range),Bits(c.farOffset),Bits(c.sharpNear),
              Bits(c.sharpFar),Bits(c.strength),Bits(c.fade),Bits(c.base)});
        Call(0x9fa0e0,{0,P(post)},{P(&source),P(&depth),flag(0),flag(2),Bits(c.gain),
             Bits(c.sigma),Bits(c.level),c.count,Bits(c.spacing),Bits(c.multiplier),
             flag(3),Bits(c.threshold),c.rays,Bits(c.angle),Bits(c.length),Bits(c.tint),
             Bits(c.decay),Bits(c.starLevel),c.passes,flag(1)});
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bloomtest::Install();
    return bloomtest::Run<bloomtest::Test>(argc>1?std::atoi(argv[1]):1024);
}

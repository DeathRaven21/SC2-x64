#include "shader_library.h"
#include "camera.h"
#include "../waterpass_fixture.h"
#include <windows.h>

namespace watertest {
using namespace sh32;
using camera32::Camera;
using floats::Bits;
struct Ref { U token,control; };
static U services[34],slots[55],*renderer=slots,wld[57],*map[2],data[0x1540/4],scene[0xcf0/4];
static U textureSlots[3],*raw=textureSlots,outputSlots[3],*head=outputSlots;
static U depth,filtered,quad,sampler,models[65],index=3;
static Vector<U> binding{0,&index,&index+1,&index+1};
static const Sample* sample;

static U __thiscall GetRenderer(U) { return P(&renderer); }
static U __thiscall GetLibrary(U) { return P(&library); }
static U __thiscall Width(U,U) { return sample->w; }
static U __thiscall Height(U,U) { return sample->h; }
static Ref* __thiscall GetHead(U,Ref* out) { *out={P(&head),0}; return out; }
static Ref* __thiscall GetDepth(U,Ref* out) { *out={P(&depth),0}; return out; }
static bool __stdcall Global(U,Text* key,Text* value,Vector<Text>* techniques) {
    if (techniques->end-techniques->begin!=1) std::abort();
    Define(key->c_str(),value->c_str(),techniques->begin->c_str());
    return sample->change;
}
static void __cdecl Recompile() { Print(22u); }
static void __stdcall Projection(Matrix4* matrix) { Print(*matrix); }
static void __stdcall Samples(Vector4* samples,U n) { Taps(samples,n); }
static void __thiscall Target(U,U* output) {
    if (output[8]!=P(&depth)) std::abort();
    if (output[4]==P(&raw)) Print(1u);
    else if (output[4]!=P(&filtered)) std::abort();
}
static void __thiscall Viewport(U,U* viewport) {
    if (viewport[0] || viewport[1] || viewport[4] || viewport[5]!=Bits(1.f)) std::abort();
    Print(viewport[2]);
    Print(viewport[3]);
}
static void __thiscall Clear(U,U c,U d,U s,U color,float z,U mask) {
    if (!c || !d || !s || color || z!=1 || mask) std::abort();
    Print(2u);
}
static void __thiscall Clip(U,U n,U enabled,Vector3* point,Vector3* normal,Matrix4* matrix) {
    if (bool(point)!=bool(enabled)) std::abort();
    Plane(n,point,normal,matrix);
}
static bool __thiscall HasUnits(U) { return (sample->flags&4)!=0; }
static bool __thiscall HasTerrain(U) { return (sample->flags&1)!=0; }
static bool __thiscall HasSky(U) { return (sample->flags&2)!=0; }
static Vector3* __thiscall Bounds(U,Vector3* v) {
    v[0]={-3,2,9};
    v[1]={17,14,11};
    return v;
}
static void Check(const Camera* camera) {
    if (!library.overrideStates || camera->pose.position.x!=0) std::abort();
}
static bool __thiscall Cull(U,const Camera* camera,Vector3* center,U pass,bool* out) {
    Check(camera);
    if (pass!=1 || center->x!=7 || center->y!=8 || center->z!=10) std::abort();
    *out=false;
    Print(5u);
    Print(camera->matrices.viewProjection);
    return false;
}
static void __stdcall Terrain(U,const Camera* camera,U pass,U phase,U water,U blend,
                              U,U,U,U,U,U,U) {
    Check(camera);
    if (pass!=1 || water || (phase!=3 && phase!=1)) std::abort();
    Print(phase==3?6u:blend?10u:7u);
}
static void __thiscall Sky(U,const Camera* camera) {
    Check(camera);
    Print(8u);
    Print(camera->matrices.viewProjection);
}
static U __cdecl Models() { return P(models); }
static void __stdcall Select(const Camera* camera,const Vector4* lod,U pass,float height) {
    Check(camera);
    Group(camera->matrices.viewProjection,*lod,height,pass);
}
static void __stdcall Submit(const Camera* camera,U,U fog,U mask,U water) {
    Check(camera);
    if (fog) std::abort();
    Print(mask);
    Print(water);
}
static void __thiscall Reset(U) {
    if (library.overrideStates) std::abort();
    Print(11u);
}
extern "C" void __cdecl WaterOffset(float* v) { Print(v[0]); Print(v[1]); }
__attribute__((naked)) static void ScreenOffset() {
    __asm__("pushl %eax; call _WaterOffset; addl $4, %esp; retl $4");
}
static void __stdcall SetProgram(U lib,U id) { if (lib!=P(&library) || id!=12) std::abort(); }
static void __thiscall Bind(U token,U slot) { if (slot!=index || token!=P(&raw)) std::abort(); }
static void __stdcall Sampler(U slot,U state) {
    if (slot!=index || state!=P(&sampler)) std::abort();
}
static void __thiscall Draw(U,U* vertex,U* args) {
    if (vertex[0]!=P(&quad) || vertex[1] || vertex[2] || vertex[3]!=3 || *args!=5) std::abort();
    Print(12u);
}
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
static void Install() {
    bvser32::Redirect();
    HookJump(0xf05a6b,(void*)&_stricmp);
    HookJump(0x461820,(void*)Global);
    HookJump(0x4611b0,(void*)Recompile);
    HookJump(0x45fa00,(void*)Projection);
    HookJump(0x45f8a0,(void*)Samples);
    HookJump(0x45f570,(void*)ScreenOffset);
    HookJump(0xa13560,(void*)Cull);
    HookJump(0xa13970,(void*)Terrain);
    HookJump(0xa121d0,(void*)Sky);
    HookJump(0x9e2b20,(void*)Models);
    HookJump(0x9e1c40,(void*)Select);
    HookJump(0x9e2520,(void*)Submit);
    HookJump(0x4612a0,(void*)SetProgram);
    HookJump(0x4613e0,(void*)Sampler);
    Word(0x1937314)=1;
    Word(0x18f9760)=P(services);
    Word(0x18f3238)=P(&renderer);
    services[1]=Fn(GetRenderer);
    services[6]=Fn(Width);
    services[7]=Fn(Height);
    services[15]=Fn(GetLibrary);
    services[20]=Fn(Draw);
    services[33]=Fn(GetHead);
    slots[38]=Fn(Viewport);
    slots[40]=Fn(Target);
    slots[42]=Fn(Clear);
    slots[43]=Fn(Reset);
    slots[54]=Fn(Clip);
    outputSlots[2]=Fn(GetDepth);
    textureSlots[2]=Fn(Bind);
    wld[2]=wld[56]=Fn(GetRenderer);
    wld[9]=Fn(Bounds);
    wld[43]=Fn(HasUnits);
    wld[44]=Fn(HasTerrain);
    wld[45]=Fn(HasSky);
    map[0]=wld;
    map[1]=data;
    scene[0x19c/4]=~0u;
    scene[0xca0/4]=P(&depth);
    U* filter=scene+0x3c0/4;
    filter[0x34/4]=P(&filtered);
    filter[0x3c/4]=P(&raw);
    filter[0x64/4]=P(&quad);
    filter[0x78/4]=12;
    filter[0xa4/4]=P(&binding);
    filter[0xa8/4]=P(&sampler);
}

struct Test {
    Test() {
        Init();
        auto& tree=library.renderStates;
        auto* n=static_cast<Node*>(std::calloc(1,sizeof(Node)));
        stats32::Init(n->key,"InverseCullState");
        n->data=P(std::calloc(1,sizeof(Vector<U>)));
        n->left=n->parent=n->right=tree.head;
        n->color=1;
        Word(tree.head)=Word(tree.head+4)=Word(tree.head+8)=P(n);
        tree.size=1;
    }
    ~Test() { Finish(); }
    void Step(const Sample& s) {
        sample=&s;
        Word(0x1527808)=s.quality;
        Call(0xa01b80,{0,P(scene)});
        Print(scene[0x19c/4]);
        U* filter=scene+0x3c0/4;
        filter[8]=s.w;
        filter[9]=s.h;
        Vector4 taps[15];
        Call(0x9fc810,{0,0,P(taps),0,P(filter),0,Bits(s.sigma)},
             {Bits(s.angle),Bits(s.gain),Bits(s.spacing)});
        Taps(taps,15);
        filter[8]/=2;
        filter[9]/=2;
        Camera camera;
        camera.matrices.view=s.view;
        camera.matrices.projection=s.projection;
        camera.matrices.viewProjection=s.combined;
        camera.scaled=s.lod;
        scene[0xce0/4]=P(&camera);
        std::memcpy(scene+0xb18/4,s.shadow.data(),sizeof s.shadow);
        data[0x1534/4]=bool(s.flags&8);
        data[0x1538/4]=Bits(s.water);
        data[0x153c/4]=Bits(s.level);
        Call(0xa01050,{},{P(scene),P(map)});
    }
};
} // namespace watertest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) return 3;
    for (auto [slot,name]:{std::pair<unsigned,const char*>{0x10c5a64,"D3DXMatrixMultiply"},
                           {0x10c5a78,"D3DXMatrixInverse"}}) {
        auto fn=GetProcAddress(dll,name);
        if (!fn) return 4;
        SetImport(slot,reinterpret_cast<void*>(fn));
    }
    watertest::Install();
    int r=watertest::Exercise<watertest::Test>(argc>1?std::atoi(argv[1]):512);
    FreeLibrary(dll);
    return r;
}

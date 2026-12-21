#include "shader_library.h"
#include "camera.h"
#include "../shadowmap_fixture.h"
#include <windows.h>

namespace shadowmap {
using namespace sh32;
struct State { U mode,value,extra; };
struct Global {
    U left,parent,right;
    Text key,value;
    Vector<Text> techniques;
    unsigned char color,nil;
};
static_assert(offsetof(Global,nil)==0x55);
static U services[16],slots[44],*renderer=slots,context[20],head[40],scene[72];
static unsigned recompiles;
static U colorToken,depthToken;
static void __cdecl RecompileAll() { ++recompiles; }
static U __thiscall GetLibrary(U) { return P(&library); }
static U __thiscall GetContext(U) { return P(context); }
static U* TargetOutput(U* result,U* ctx,U token) {
    Target(ctx[1],ctx[2],ctx[3],(ctx[4]&255)!=0);
    result[0]=token;
    result[1]=0;
    return result;
}
static U* __thiscall Color(U,U* out,U* ctx) { return TargetOutput(out,ctx,P(&colorToken)); }
static U* __thiscall Depth(U,U* out,U* ctx) { return TargetOutput(out,ctx,P(&depthToken)); }
static void __thiscall ClearTarget(U,U c,U d,U s,U color,float z,U mask) {
    Clear(c,d,s,color,z,mask);
}
static void __thiscall ClearTextures(U) {}
static void __thiscall SetOutput(U,U* output) {
    if (output[4]!=P(&colorToken) || output[8]!=P(&depthToken)) std::abort();
}
static void __thiscall View(U,U* viewport) {
    Viewport(viewport[0],viewport[1],viewport[2],viewport[3],
             floats::FromBits(viewport[4]),floats::FromBits(viewport[5]));
}
static void __stdcall BindMatrix(Matrix4* m) { Print(*m); }
static void __stdcall BindVector(Vector4* v) { Print(*v); }
static void __stdcall BindArray(std::array<Vector4,4>* v,U count) {
    if (count!=4) std::abort();
    Print(*v);
}
static U __cdecl Models() { return P(scene); }
static void __stdcall Discard(U,U) {}
static void __stdcall Submit(camera32::Camera* camera,U* fog,U water,U mask) {
    if (*fog || water) std::abort();
    Print(camera->matrices.viewProjection);
    Print(mask); Print(U(library.overrideStates!=0));
}
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
static void Install() {
    bvser32::Redirect();
    HookJump(0xf05a6b,(void*)&_stricmp);
    HookJump(0x4611b0,(void*)RecompileAll);
    HookJump(0x45fa00,(void*)BindMatrix);
    HookJump(0x45f800,(void*)BindVector);
    HookJump(0x45f8a0,(void*)BindArray);
    HookJump(0x9e2b20,(void*)Models);
    HookJump(0x9e21a0,(void*)Discard);
    HookJump(0x9e2770,(void*)Submit);
    Word(0x1937314)=1;
    Word(0x18f9760)=P(services);
    Word(0x18f3238)=P(&renderer);
    services[15]=Fn(GetLibrary);
    slots[2]=Fn(GetContext);
    slots[11]=Fn(Color);
    slots[13]=Fn(Depth);
    slots[38]=Fn(View);
    slots[40]=Fn(SetOutput);
    slots[42]=Fn(ClearTarget);
    slots[43]=Fn(ClearTextures);
    context[10]=P(head);
}

static Vector<State>* Preset(Tree& tree,const char* key) {
    auto* n=static_cast<Node*>(std::calloc(1,sizeof(Node)));
    auto* states=static_cast<Vector<State>*>(std::calloc(1,sizeof(Vector<State>)));
    states->begin=static_cast<State*>(std::malloc(2*sizeof(State)));
    states->cap=states->end=states->begin+2;
    states->begin[0]={6,2,0};
    states->begin[1]={5,2,0};
    stats32::Init(n->key,key);
    n->data=P(states);
    n->left=n->parent=n->right=tree.head;
    n->color=1;
    Word(tree.head)=Word(tree.head+4)=Word(tree.head+8)=P(n);
    tree.size=1;
    return states;
}
static void Defines(U p) {
    auto& v=*reinterpret_cast<Global*>(p);
    if (v.nil) return;
    Defines(v.left);
    Constant(v.key.c_str(),v.value.c_str());
    for (auto* s=v.techniques.begin;s!=v.techniques.end;++s) std::printf("%s ",s->c_str());
    Defines(v.right);
}

struct Original {
    Vector<State>* sampler;
    U state[100]{};
    Original() {
        Init();
        sampler=Preset(library.samplers,"ShadowSampler");
        Preset(library.renderStates,"DepthOutState");
        recompiles=0;
        state[1]=~0u;
    }
    ~Original() {
        Call(0xa0cf10,{0,0,0,0,P(state)});
        Finish();
    }
    void Draw(const Sample& test,U quality,bool empty) {
        U target=10,formats[3]={},count=0;
        if (test.bits&1) formats[count++]=3;
        if (test.bits&2) formats[count++]=4;
        if (test.bits&4) formats[count++]=6;
        head[31]=P(&target);
        head[32]=head[33]=P(&target+bool(test.bits&8));
        head[35]=P(formats);
        head[36]=head[37]=P(formats+count);
        Word(0x1527800)=quality;
        Call(0xa0cb80,{},{P(state)});
        Quality(state[5],floats::FromBits(state[6]),floats::FromBits(state[7]),
                floats::FromBits(state[8]),floats::FromBits(state[9]));
        Print(recompiles);
        Print(sampler->begin[0].value);
        Defines(Word(library.globals.head+4));
        std::memcpy(state+26,&test.camera,sizeof(Matrix4));
        std::memcpy(state+42,&test.receiver,sizeof(Matrix4));
        std::memcpy(state+58,&test.ortho,sizeof(Matrix4));
        std::memcpy(state+74,&test.compare,sizeof(Matrix4));
        if (empty) Call(0xa0cff0,{},{P(state)});
        else {
            Call(0xa0cf70,{P(state)});
            Call(0xa0f040,{0,P(state)},{0});
        }
        if (library.overrideStates) std::abort();
    }
};
}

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
    shadowmap::Install();
    auto result=shadowmap::Exercise<shadowmap::Original>(argc>1 ? std::atoi(argv[1]) : 256);
    FreeLibrary(dll);
    return result;
}

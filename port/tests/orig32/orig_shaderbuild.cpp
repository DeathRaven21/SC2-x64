#include "shader_library.h"
#include "vfs.h"
#include "script_state.h"
#include "../shaderbuild_fixture.h"

namespace shaderbuild {
using namespace sh32;
struct Entry { int index; D3DXCONSTANT_DESC desc; ID3DXConstantTable* table; D3DXHANDLE handle; };
struct State { U state,value,extra; };
struct Indices { int vertex,pixel; };
static U cdSlots[16],cd[]{P(cdSlots)},renderer[40];
static U __cdecl GetCD() { return P(cd); }
static U __thiscall GetLibrary(U) { return P(&library); }
static U __thiscall GetRenderer(U) { return P(renderer); }
template<class T,class F> static void Walk(U current,F& visit,bool flag) {
    auto* node=reinterpret_cast<Node*>(current);
    if (node->nil) return;
    Walk<T>(node->left,visit,flag);
    auto* list=reinterpret_cast<Vector<T>*>(node->data);
    visit(node->key.c_str(),list->begin,list->end,flag);
    Walk<T>(node->right,visit,flag);
}
template<class T,class F> static void TreeValues(const Tree& tree,F visit,bool flag) {
    Number(tree.size);
    Walk<T>(Word(tree.head+4),visit,flag);
}
static void Exercise(const char* root) {
    vfs32::Paths paths=archives ? vfs32::Paths{{"effects.scd","/"}} : vfs32::Paths{{"effects","/effects"}};
    vfs32::Vfs files(paths,root);
    library={};
    auto* globals=reinterpret_cast<Indices*>(0x1527b28);
    for (U i=0;i<semantics;++i) Call(0x45f360,{P(globals+i)});
    Temp key(global);
    Call(0x45fd90,{0,key.Get()},{P(&library)});
    if (archives) Call(0x461de0,{},{P(&library)});
    else Requests([](const Defines& defs,const char* state) {
        return sh32::GetProgram(path,"Main",defs,state,0x4000+n,n&1,false);
    });
    TreeValues<State>(library.samplers,Preset<State>,true);
    TreeValues<State>(library.renderStates,Preset<State>,false);
    auto& variants=library.variants;
    U count=variants.begin ? U(variants.end-variants.begin) : 0;
    Number(count);
    for (auto* v=variants.begin;v!=variants.end;++v) {
        if (archives && v->vertexCode && !v->vertex && v->pixelCode && !v->pixel)
            Call(0x463460,{0,0,0,0,P(v)},{P(&library)});
        Name(v->path.c_str());
        Name(v->technique.c_str());
        std::fwrite(v->digest,1,16,stdout);
        Code(reinterpret_cast<ID3DXBuffer*>(v->vertexCode),v->vertex!=0);
        Code(reinterpret_cast<ID3DXBuffer*>(v->pixelCode),v->pixel!=0);
        TreeValues<U>(v->vertexSamplers,Sampler,false);
        TreeValues<U>(v->pixelSamplers,Sampler,true);
    }
    Number(library.vertex.size);
    Number(library.pixel.size);
    for (auto* ptr=library.entries.begin;ptr!=library.entries.end;++ptr) {
        auto* c=reinterpret_cast<Entry*>(*ptr);
        Constant(c->index,c->desc,c->table,c->handle);
    }
    for (U i=0;i<semantics;++i) Pair(globals[i].vertex,globals[i].pixel);
    if (archives)
        std::fprintf(stderr,"pairs=%u vertex=%u pixel=%u samplerPresets=%u renderPresets=%u\n",
            count,library.vertex.size,library.pixel.size,library.samplers.size,library.renderStates.size);
    sh32::Finish();
}
} // namespace shaderbuild
#include "../shaderbuild_script.inc"
int main(int argc,char** argv) {
    using namespace shaderbuild;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) return 3;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    HookJump(0x4332a0,Fn(GetCD));
    HookJump(0xf05a6b,Fn(&_stricmp));
    cdSlots[1]=P(Fn(GetRenderer));
    cdSlots[15]=P(Fn(GetLibrary));
    renderer[39]=P(&device);
    auto link=[&](U slot,const char* symbol) {
        auto proc=GetProcAddress(dll,symbol);
        Expect(proc);
        SetImport(slot,Fn(proc));
    };
    link(0x10c5a5c,"D3DXCreateBuffer");
    link(0x10c5a60,"D3DXCompileShader");
    link(0x10c5a88,"D3DXGetShaderConstantTable");
    link(0x10c5a8c,"D3DXGetPixelShaderProfile");
    link(0x10c5a90,"D3DXGetVertexShaderProfile");
    int result=Run(argc,argv);
    disk32::Finish();
    FreeLibrary(dll);
    return result;
}

#include "shader_library.h"
#include "../shaderops_fixture.h"

namespace shaderops {
using namespace sh32;
static U cdSlots[16],cd[]{P(cdSlots)},renderer[40],slots[12],pipeline[2];
static Vector<State> more;
static Vector<U>* remembered;
static U __cdecl GetCD() { return P(cd); }
static U __thiscall Renderer(U) { return P(renderer); }
static U* __thiscall Pipeline(U,U* out) {
    out[0]=P(pipeline);
    out[1]=0;
    return out;
}
static void Insert(Tree& tree,const char* name,U data) {
    auto* n=static_cast<Node*>(std::calloc(1,sizeof(Node)));
    stats32::Init(n->key,name);
    n->data=data;
    n->left=n->parent=n->right=tree.head;
    n->color=1;
    Word(tree.head)=Word(tree.head+4)=Word(tree.head+8)=P(n);
    tree.size=1;
}
template<class T> static U Copy(const T* p,U count) {
    auto* v=static_cast<Vector<T>*>(std::calloc(1,sizeof(Vector<T>)));
    v->begin=static_cast<T*>(std::malloc(count*sizeof(T)));
    v->end=v->cap=v->begin+count;
    std::memcpy(v->begin,p,count*sizeof(T));
    return P(v);
}
static U __stdcall Compile(Library* owner,Variant* variant,U cache) {
    Expect(owner==&library && !cache);
    Defines defs;
    for (auto* d=variant->defines.begin;d!=variant->defines.end;++d)
        defs.emplace_back(d->key.c_str(),d->value.c_str());
    if (!CompileTrace(variant->path.c_str(),variant->technique.c_str(),variant->flags,
                      variant->option,defs)) return 0;
    variant->vertex=P(NewObject());
    if (!missingStage) variant->pixel=P(NewObject());
    U color[]{0,1,2},diffuse[]{created,1,4};
    Insert(variant->vertexSamplers,"Color",Copy(color,3));
    Insert(variant->pixelSamplers,"Diffuse",Copy(diffuse,3));
    Call(0x466aa0,{P(&library.variants)},{P(variant)});
    return 1;
}
static void Start() {
    bvser32::Redirect();
    HookJump(0x4332a0,Fn(GetCD));
    HookJump(0x462d80,Fn(Compile));
    HookJump(0xf05a6b,Fn(&_stricmp));
    cdSlots[1]=P(Fn(Renderer));
    renderer[0]=P(slots);
    renderer[39]=P(&device);
    slots[8]=P(Fn(Pipeline));
    pipeline[1]=P(&manager);
}
static void Begin() {
    remembered=nullptr;
    Init();
    Insert(library.samplers,"Linear",Copy(sampler,6));
    Insert(library.renderStates,"Blend",Copy(render,4));
    more={0,extra,extra+2,extra+2};
}
static int FindProgram(const std::string& file,const std::string& tech,const Defines& defs,
                   const std::string& state,U flags,bool opt,bool globals) {
    int id=GetProgram(file,tech,defs,state,flags,opt,globals);
    Emit('i',id);
    return id;
}
static void Global(const std::string& name,const std::string& value,const Names& names) {
    Temp key(name),val(value);
    std::vector<Text> data(names.size());
    for (U i=0;i<data.size();++i) stats32::Init(data[i],names[i].c_str());
    auto v=View(data);
    Emit('g',Call(0x461820,{},{P(&library),key.Get(),val.Get(),P(&v)})&255);
    for (auto& t:data) stats32::Take(t);
}
static void Bind(int p,const char* name,const char* samplerName) {
    Temp key(name),s(samplerName);
    U result[2]{};
    Call(0x460f20,{0,U(p)},{P(&library),P(result),key.Get(),s.Get()});
    auto* v=reinterpret_cast<Vector<U>*>(result[0]);
    Expect(v);
    Describe(v->begin,v->end,result[1]!=0,remembered==v);
    if (!p && !remembered) remembered=v;
}
static void Set(int p) { SetProgram(p); }
static void Query(int p,const Defines& defs,const std::string& state) {
    Temp key(state);
    Pairs pairs(defs);
    auto a=Call(0x4615f0,{0,U(p),0,0,0,P(&library)});
    auto b=Call(0x4616a0,{P(&library),U(p)});
    auto c=Call(0x461650,{0,0,0,0,0,key.Get()},{P(&library)});
    auto d=Call(0x461740,{P(&pairs.view)},{P(&library),key.Get()});
    Emit('q',a&255,b&255,c&255,d&255);
}
static void Apply() { U ref=P(&more); Call(0x461550,{},{P(&ref)}); }
static void Override(bool on) { library.overrideStates=on ? P(&more) : 0; }
static void Filter(U level) {
    Call(0x461c20,{level},{P(&library)});
    auto* n=reinterpret_cast<Node*>(Word(library.samplers.head));
    Call(0x4613e0,{},{2,n->data});
    Call(0x4613e0,{},{0,0});
}
static void Mip(U i,U m,float b) { Call(0x461490,{},{i,m,floats::Bits(b)}); }
static void End() { Finish(); }
} // namespace shaderops
#include "../shaderops_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return shaderops::Run(argc>1 ? std::atoi(argv[1]) : 1024);
}

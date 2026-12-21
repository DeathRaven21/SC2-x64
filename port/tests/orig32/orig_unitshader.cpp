#include "unitmaterial.h"
#include "../unitshader_fixture.h"

namespace unitmaterial {
static U service[16],shaders,device[46],*renderer=device,table[7];
static U indices[14][2],samplers[14];
static sh32::Vector<U> stages[14];
static Sheet sheets[15];
static U __thiscall Library(U) { return P(&shaders); }
static Ref* __thiscall Get(Sheet* s,Ref* out) {
    Resolve(s->id);*out={s,0};return out;
}
static void __thiscall Set(Sheet* s,U stage) { Bound(s->id,stage); }
static void __thiscall Clear(U,U stage) { Bound(0,stage); }
static int __stdcall Compile(U lib,Text* file,Text* tech,sh32::Vector<sh32::Define>* defs,
                             Text* state,U flags,U opt,U globals) {
    Check(lib==P(&shaders));
    for (auto* p=defs->begin;p!=defs->end;++p) { Field(p->key.c_str());Field(p->value.c_str()); }
    return Program(file->c_str(),tech->c_str(),state->c_str(),flags,opt,globals);
}
static Binding* __thiscall Sample(U id,U lib,Binding* out,Text* name,Text* sampler) {
    Check(lib==P(&shaders));
    U i=Bind(id,name->c_str(),sampler->c_str())%14;
    auto* v=indices[i];
    for (U j=0;j<2;++j) v[j]=Stage(i,j);
    stages[i]={0,v,v+StageCount(i),v+2};
    *out={P(stages+i),P(samplers+i)};
    return out;
}
static void __stdcall Active(U lib,int p) { Check(lib==P(&shaders));Use(p); }
static void __stdcall ApplySampler(U stage,U* sampler) { Sampler(stage,U(sampler-samplers)); }
template<class Fn> U Address(Fn f) { return P(reinterpret_cast<void*>(f)); }
void Install() {
    bvser32::Redirect();
    *reinterpret_cast<uint8_t*>(0x1937314)=1;
    *reinterpret_cast<U*>(0x18f9760)=P(service);
    *reinterpret_cast<U*>(0x18f3238)=P(&renderer);
    service[15]=Address(Library);
    device[44]=Address(Clear);
    table[5]=Address(Get);
    table[2]=table[6]=Address(Set);
    for (U i=0;i<15;++i) sheets[i]={table,i+1};
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0x460900,reinterpret_cast<void*>(Compile));
    HookJump(0x460f20,reinterpret_cast<void*>(Sample));
    HookJump(0x4612a0,reinterpret_cast<void*>(Active));
    HookJump(0x4613e0,reinterpret_cast<void*>(ApplySampler));
}
void Run(const Input&) {
    Material m{};
    Check(Call(0x9d9e20,{},{P(&m)})==P(&m));
    stats32::Init(m.file,"unit.hlsl");
    stats32::Init(m.technique,"Unit");
    stats32::Init(m.state,"DefaultState");
    sh32::Pairs pairs(Defines());
    m.defines=pairs.view;
    m.mode=serial%4;
    m.alpha=Alpha();
    for (U i=0;i<8;++i) stats32::Init(m.samplers[i],("s"+std::to_string(i)).c_str());
    for (U i=0;i<12;++i) if (Texture(i)) m.textures[i].sheet=sheets+i;
    U shadow[96]{};
    shadow[0x16c/4]=P(sheets+12);
    shadow[0x174/4]=P(sheets+13);
    Exercise([&](U p,U w,U l,U flags) { return Call(0x9dd520,{0,P(&m)},{p,w,l,flags}); },
        [&](U l,U w,U flags,U sh,bool f,bool z) {
            Ref fog{f?sheets+14:nullptr,0};
            reinterpret_cast<uint8_t*>(shadow)[10]=sh==2;
            Call(0x9dca90,{0,l,w},{P(&m),flags,sh?P(shadow):0,P(&fog),U(z)});
        });
    m.defines={};
    Call(0x9d9ff0,{},{P(&m)});
}
} // namespace unitmaterial
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    unitmaterial::Install();
    return unitmaterial::Loop(argc,argv,unitmaterial::Run);
}
#include "unitmaterial.h"

namespace unitmaterial {
static U service[16],factory[12],sheet[5],*resources=factory,shaders;
static Sheet loaded[8]{};
static U __thiscall Resources(U) { return P(&resources); }
static U __thiscall Library(U) { return P(&shaders); }
static bool __thiscall IsReady(Sheet* s) { return Ready(s->id); }
static Ref* __thiscall Request(U self,Ref* out,const char* path,U watcher,U fallback) {
    Check(self==P(&resources));
    U id=Load(path,watcher!=0,fallback&255);
    loaded[id]={sheet,id};
    *out={id?loaded+id:nullptr,0};
    return out;
}
static bool __stdcall Blending(U lib) { Check(lib==P(&shaders));Field("blend");return Blend(); }
static bool __stdcall Testing(U lib,Text* state) {
    Check(lib==P(&shaders));
    Field("alpha");Field(state->c_str());return Alpha();
}
static Binding* __thiscall Sample(U id,U lib,Binding* out,Text* name,Text* sampler) {
    Check(lib==P(&shaders));
    U i=Bind(id,name->c_str(),sampler->c_str());
    *out={i+1,i+41};
    return out;
}
template<class Fn> U Address(Fn f) { return P(reinterpret_cast<void*>(f)); }
void Install() {
    *reinterpret_cast<uint8_t*>(0x1937314)=1;
    *reinterpret_cast<U*>(0x18f9760)=P(service);
    service[14]=Address(Resources);
    service[15]=Address(Library);
    factory[11]=Address(Request);
    sheet[4]=Address(IsReady);
    HookJump(0x461650,reinterpret_cast<void*>(Blending));
    HookJump(0x461740,reinterpret_cast<void*>(Testing));
    HookJump(0x460f20,reinterpret_cast<void*>(Sample));
}
void Run(const Input& input) {
    Blueprint bp{};
    for (U i=0;i<20;++i) stats32::Init(bp.text[i],input.text[i].c_str());
    bp.ordinal=input.ordinal;
    struct Control { U* ops;int strong,weak; };
    struct Pair { Material* material;Control* control; } handle{};
    Check(Call(0x9dc0b0,{0,P(&bp)},{P(&handle),input.watcher?P(&bp):0})==P(&handle));
    auto* m=handle.material;
    Field(m->file.c_str());Field(m->technique.c_str());Field(m->state.c_str());
    for (auto* p=m->defines.begin;p!=m->defines.end;++p) { Field(p->key.c_str());Field(p->value.c_str()); }
    Flags(m->blend,m->alpha,m->animateUV);
    Flags(m->mode,m->ordinal);
    for (auto& sampler:m->samplers) Field(sampler.c_str());
    for (U i=0;i<8;++i) Flags(m->textures[i].sheet?m->textures[i].sheet->id:0);
    for (auto& p:m->passes) {
        for (int id:p.programs) Check(id==-1);
        Check(!(p.bound&255));
    }
    auto& pass=m->passes[serial%6];
    auto bind=[&](U id) { Call(0x9dc310,{0,0,0,0,P(&pass)},{P(m),id}); };
    bind(~0u);Check(!(pass.bound&255));
    bind(serial%41);
    bind(2000);
    Check((pass.bound&255)==1 && binding==14);
    for (U i=0;i<14;++i) Check(pass.bindings[i].stages==i+1 && pass.bindings[i].sampler==i+41);
    Flags(Call(0x9dca10,{0,0,0,0,P(m)})&255);
    auto* c=handle.control;
    Check(--c->strong==0);
    Call(c->ops[1],{0,P(c)});
    Check(--c->weak==0);
    Call(c->ops[2],{0,P(c)});
    for (auto& s:bp.text) stats32::Take(s);
}
} // namespace unitmaterial
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    unitmaterial::Install();
    return unitmaterial::Loop(argc,argv,unitmaterial::Run);
}
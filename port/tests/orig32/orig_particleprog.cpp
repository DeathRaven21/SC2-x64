#include "engine_stats.h"
#include "../particleprog_fixture.h"

namespace particleprog {
using stats32::Text;
using stats32::Vector;
struct Def { Text name,value; };
struct Control { U vt,strong,weak; };
struct Sheet { U* vt; U id; };
struct Ref { Sheet* sheet; Control* control; };
struct Texture { U header[9]; Ref cached; };
struct Binding { U* stages; U* sampler; };
struct Beam {
    Ref textures[2];
    int blend,program;
    Binding bindings[2];
};
struct ParticleData {
    bool drag,distortion;
    Ref textures[3];
    int features,blend,depth;
};
struct Particle { float order; ParticleData data; };
struct Trail { float order; Ref textures[2]; int blend; };
struct ParticleProgram {
    ParticleData data;
    int program;
    Binding bindings[4];
    U storage[8];
};
struct TrailProgram {
    Ref textures[2];
    int blend,unused,program;
    Binding bindings[2];
    U storage[8];
};
struct ParticleInput {
    float values[28];
    Texture* textures[3];
    int features,unused,blend,depth;
    bool drag,distortion;
};
struct TrailInput {
    float values[18],order,parameter;
    Texture* textures[2];
    int blend;
};
static_assert(sizeof(ParticleProgram)==0x6c && sizeof(TrailProgram)==0x4c);
static_assert(sizeof(ParticleInput)==0x90 && sizeof(TrailInput)==0x5c);

static U deviceSlots[16],device=P(deviceSlots),shader,sheetSlots[5];
static U stages[4],samplers[4];
static Control controls[5];
static Sheet sheets[5];
static Texture tex[5];

static U __cdecl Device() { return P(&device); }
static U __thiscall Library(void*) { return P(&shader); }
static bool __thiscall IsReady(Sheet* sheet) { return Ready(sheet->id); }
static int __stdcall Program(U library,Text* path,Text* name,Vector<Def>* defs,Text* state,U type,U a,U b) {
    Check(library==P(&shader));
    for (auto* d=defs->begin;d!=defs->end;++d) Define(d->name.c_str(),d->value.c_str());
    return Compile(path->c_str(),name->c_str(),state->c_str(),type,(a&255)!=0,(b&255)!=0);
}
static Binding* __thiscall GetBinding(void* id,U library,Binding* out,Text* name,Text* sampler) {
    Check(library==P(&shader));
    auto i=Bind(int(P(id)),name->c_str(),sampler->c_str());
    stages[i]=1+i;
    samplers[i]=11+i;
    *out={stages+i,samplers+i};
    return out;
}

void Setup() {
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x460900,reinterpret_cast<void*>(Program));
    HookJump(0x460f20,reinterpret_cast<void*>(GetBinding));
    deviceSlots[15]=P(reinterpret_cast<void*>(Library));
    sheetSlots[4]=P(reinterpret_cast<void*>(IsReady));
    for (U i=1;i<5;++i) {
        sheets[i]={sheetSlots,i};
        controls[i]={0,1,1};
        tex[i].cached={sheets+i,controls+i};
    }
}

template<class T> static void Trace(const T& pg) {
    std::printf("P%d ",pg.program);
    if (pg.program!=-1)
        for (auto binding:pg.bindings) std::printf("%u/%u ",*binding.stages,*binding.sampler);
}
template<unsigned N> static void Set(Ref (&out)[N],const Key& k) {
    for (unsigned i=0;i<N;++i)
        out[i]={k.texture[i] ? sheets+k.texture[i] : nullptr,k.owner[i] ? controls+k.owner[i] : nullptr};
}

static bool BeamLess(Beam& a,Beam& b) { return Call(0x4bd8d0,{P(&b),P(&a)})&255; }
static bool ParticleLess(Particle& a,Particle& b) { return Call(0x4bedc0,{0,P(&b),0,0,P(&a)})&255; }
template<class T> static bool Compare(U f,T& a,T& b) { return Call(f,{0,P(&b),P(&a)})&255; }

void Test(const Key& a,const Key& b) {
    ParticleInput p{};
    TrailInput t{};
    t.order=p.values[21]=a.order;
    t.blend=p.blend=a.blend;
    p.features=a.features;
    p.depth=a.depth;
    p.drag=a.drag;
    p.distortion=a.distortion;
    for (unsigned j=0;j<3;++j) {
        p.textures[j]=a.texture[j] ? tex+a.texture[j] : nullptr;
        if (j<2) t.textures[j]=p.textures[j];
    }

    Beam bp{};
    Call(0x4bd8b0,{P(&bp)});
    bp.blend=a.blend;
    Set(bp.textures,a);
    Call(0x4bd940,{0,0,0,0,0,P(&bp)});
    Trace(bp);
    std::printf("r%d ",int(Call(0x4bd910,{0,0,0,0,P(&bp)})&255));

    ParticleProgram pp{};
    Check(Call(0x4c01b0,{0,P(&p)},{P(&pp),0})==P(&pp));
    Trace(pp);
    std::printf("r%d ",int(Call(0x4bfe20,{0,0,0,0,P(&pp)})&255));
    TrailProgram tp{};
    Check(Call(0x4c1a80,{},{P(&tp),P(&t),0})==P(&tp));
    Trace(tp);

    Beam bb{};
    bb.blend=b.blend;
    Set(bb.textures,b);
    Particle pa{a.order,pp.data},pb{};
    Call(0x4bfbd0,{P(&pb)});
    pb.order=b.order;
    pb.data={b.drag,b.distortion,{},b.features,b.blend,b.depth};
    Set(pb.data.textures,b);
    Trail ta{},tb{};
    Check(Call(0x4beed0,{},{P(&ta),P(&t)})==P(&ta));
    Call(0x4beec0,{P(&tb)});
    tb.order=b.order;
    tb.blend=b.blend;
    Set(tb.textures,b);
    std::printf("%d%d %d%d%d %d%d%d ",BeamLess(bp,bb),BeamLess(bb,bp),
                ParticleLess(pa,pb),ParticleLess(pb,pa),Compare(0x4bee60,pa,pb),
                Compare(0x4bf020,ta,tb),Compare(0x4bf020,tb,ta),Compare(0x4bf080,ta,tb));
    Particle pc{};
    Trail tc{};
    Call(0x4c29e0,{P(&pc),P(&pa)});
    Call(0x4c2d50,{P(&tc),P(&ta)});
    Call(0x4c2a80,{0,0,0,0,P(&pc),P(&pb)});
    Call(0x4c2dc0,{0,0,0,0,P(&tc)},{P(&tb)});
    std::printf("%d%d ",Compare(0x4bee60,pc,pb),Compare(0x4bf080,tc,tb));
    Print(pc.order);
    Print(tc.order);
    Call(a.drag ? 0x4c2a60 : 0x4c2a70,{P(&pc)});
    Call(a.drag ? 0x4c2da0 : 0x4c2db0,{P(&tc)});
    Call(0x4bfcd0,{},{P(&ta)});
    Call(0x4c2010,{},{P(&tp)});
    Call(0x4c0d00,{},{P(&pp)});
    for (unsigned i=1;i<5;++i) Check(controls[i].strong==1);
}

void Finish() {}
} // namespace particleprog
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return particleprog::Run(argc,argv);
}

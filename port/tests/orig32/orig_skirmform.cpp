#include "skirm_idle.h"
#include "skirm_resource.h"
#include "statvalues.h"
#include "../skirmform_fixture.h"

namespace skirmform {
using namespace platoon32;
struct Original final : skirmidle::Original {
    static inline Original* ctx=nullptr;
    U spec[0xd8/4]{},vt[8]{},platoon[0x70/4]{},job[0x58/4]{};
    struct Squad { stats32::Text category{}; int min,max; stats32::Text role{},formation{}; } squad;
    std::string calls;
    bool found;
    static U __thiscall Find(void*,stats32::Text* key) {
        ctx->calls+='['+std::string(key->c_str())+']';
        return ctx->found ? P(ctx->platoon):0;
    }
    static U __thiscall Parse(void* rules,category32::Category* out,const char* key) {
        ctx->calls+=key;
        out->Init();out->helper=P(rules);out->Add(32);
        return P(out);
    }
    static U __thiscall Self(U p) { return p; }
    explicit Original(Case c) : skirmidle::Original({c.i},false),found(c.Found()) {
        ctx=this;
        world.sim.rules.vt[32]=P(reinterpret_cast<void*>(Find));
        world.sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        stats32::Init(squad.category,"Test");
        stats32::Init(squad.role,"Attack");
        stats32::Init(squad.formation,"Wedge");
        squad.min=c.Min();squad.max=c.Max();
        platoon[0x64/4]=P(&squad);platoon[0x68/4]=P(&squad+1);
        base[0xa0/4]=Bits(10);base[0xa8/4]=Bits(5);base[0xac/4]=Bits(12);
        base[0x40/4]=P(job);
        job[0x18/4]=P(&self);job[0x20/4]=P(&pointer);job[0x24/4]=P(&pointer+1);
        item[0]=0x138b384;item[0x5c/4]=0;
        item[0x48/4]=P(spec);item[0x20/4]=item[0x3c/4]=15;
        Assign(P(item)+8,"Attack");Assign(P(item)+0x24,"Home");
        strategy[0xf8/4]=c.Change();
        vt[5]=P(reinterpret_cast<void*>(AsEngineer));
        vt[7]=P(reinterpret_cast<void*>(Self));
        spec[0]=P(vt);spec[0x20/4]=spec[0xcc/4]=15;
        Assign(P(spec)+8,"Attack");Assign(P(spec)+0xb4,pattern);
        spec[0x64/4]=U(c.Announce())+(U(c.Fail())<<8);
        spec[0x6c/4]=c.Limit();
        spec[0xd0/4]=c.Plan(); spec[0xd4/4]=c.Alternate();
        bp[0x5c/4]=32;
        if (c.Pool()) {
            U pool=Call(0x80edf0,{0,P(world.army)},{P(""),P("")});
            Assign(pool+0xa0,"ArmyPool");
            for (U i=0;i<skirmidle::N;++i) {
                U p=units[i].Obj();
                Word(p+0xb0)=Bits(float(c.Position(i)));Word(p+0xb4)=Bits(9);Word(p+0xb8)=Bits(5);
                if (c.SameBase(i)) Word(p+0x880)=P(base);
                Call(0x8421d0,{},{pool,p});
            }
        }
    }
    ~Original() {
        Call(0x4034a0,{0,P(spec)+0xb4});
        ctx=nullptr;
    }
    void Default() { Call(0x947760,{0,P(item)},{P(&self)}); }
    void Sweep() { Call(0x94f4d0,{0,P(job)}); }
    void Snapshot() {
        Dump();Value(item[0x60/4]);
        for (U i=0;i<Size();++i) {
            U p=world.list[i];
            Value(Word(p+0x12c)&255);Value(Word(p+0x12c)>>24);
            std::printf("(%s)",Text(p+0x68));
        }
        std::printf("{%s}",calls.c_str());
        calls.clear();
    }
    void Final() { Value(item[0x5c/4]);Value(item[0x60/4]); }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107eb90);Call(0x107ed30);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    return skirmform::Cases<skirmform::Original>(argc,argv);
}

#include "skirm_idle.h"
#include "ai_marker.h"
#include "skirm_resource.h"
#include "statvalues.h"
#include "platoon_factories.h"
#include "../skirmplans_fixture.h"

namespace skirmplans {
using namespace platoon32;
using skirmres::Bits;
struct Original final : skirmidle::Original {
    static inline Original* ctx=nullptr;
    const Record& record;
    U spec[0xd8/4]{},vt[8]{},platoon[0x70/4]{},bp2[0x64/4]{};
    unit32::Unit members[24];
    struct GlobalSquad { stats32::Text category{}; int min,max; stats32::Text role{},formation{}; };
    GlobalSquad groups[2]{};

    marker32::Utility graphs{P(&world.sim)};
    category32::Category empty{};
    U weapon[0xb4/4]{},slot=P(weapon),attacker[0xb0/4]{0x1367f84};
    static U __thiscall Lookup(void*,const char* key) {
        Check(std::strcmp(key,"ENGINEER")==0);
        return P(&ctx->empty);
    }
    static U __thiscall Find(void*,stats32::Text* key) {
        std::printf("[%s]",key->c_str());
        return P(ctx->platoon);
    }
    static U __thiscall Parse(void* rules,category32::Category* out,const char* key) {
        int i=ctx->record.Index(key);
        Check(i>=0 || ctx->record.launch);
        std::printf("{%s}",key);
        out->Init();out->helper=P(rules);out->Add(32+i);
        return P(out);
    }
    static U __thiscall Self(U p) { return p; }
    static U Task(const std::string& key) {
        if (key=="-") return 38;
        for (U i=0;i<38;++i) {
            stats32::Text name{};
            Check(Call(0x932f70,{i,0,0,0,P(&name)})==P(&name));
            if (stats32::Take(name)==key) return i;
        }
        std::abort();
    }
    explicit Original(const Record& r) : skirmidle::Original({1},false),record(r) {
        ctx=this;
        world.sim.data[0x8f4/4]=graphs.obj;
        empty.Init();
        world.sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        world.sim.rules.vt[32]=P(reinterpret_cast<void*>(Find));
        world.sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        base[0xa0/4]=Bits(10);base[0xa8/4]=Bits(5);base[0xac/4]=Bits(12);
        item[0]=0x138b384;item[0x5c/4]=0;
        item[0x48/4]=P(spec);item[0x20/4]=item[0x3c/4]=15;
        Assign(P(item)+8,r.id.c_str());Assign(P(item)+0x24,"Home");
        strategy[0xf8/4]=r.change;
        vt[5]=P(reinterpret_cast<void*>(AsEngineer));
        vt[7]=P(reinterpret_cast<void*>(Self));
        spec[0]=P(vt);spec[0x20/4]=spec[0xcc/4]=15;
        Assign(P(spec)+8,r.id.c_str());Assign(P(spec)+0xb4,r.pattern.c_str());
        spec[0xd0/4]=Task(r.primary);spec[0xd4/4]=Task(r.alternate);
        platoon[0x64/4]=P(groups);platoon[0x68/4]=P(groups+r.squads.size());
        bp[0x5c/4]=32;bp2[0x5c/4]=33;
        U pool=Call(0x80edf0,{0,P(world.army)},{P(""),P("")});
        Assign(pool+0xa0,"ArmyPool");
        U j=0;
        for (U i=0;i<r.squads.size();++i) {
            auto& g=groups[i];
            auto& s=r.squads[i];
            stats32::Init(g.category,s.category.c_str());
            stats32::Init(g.role,s.role.c_str());stats32::Init(g.formation,s.formation.c_str());
            g.min=s.min;g.max=s.max;
            for (int k=0;k<r.Members(s);++k,++j) {
                U p=members[j].Obj();
                Word(p+0x198)=j+1;Word(p+0x19c)=P(i ? bp2:bp);
                Word(p+0x1ac)=P(world.sim.data);Word(p+0x1b0)=P(world.army);
                Word(p+0xb0)=Bits(10.f+j*.25f);Word(p+0xb8)=Bits(5);
                Call(0x8421d0,{},{pool,p});
            }
        }
        Check(j==r.count);
        if (r.launch && r.primary=="RogueNanite") {
            weapon[0xb0/4]=Bits(r.change ? 200.f:300.f);
            attacker[0x90/4]=P(&slot);attacker[0x94/4]=P(&slot)+4;
            attacker[0x40/4]=members[0].Obj();
            Word(members[0].Obj()+0x848)=P(attacker);
        }
    }
    void Child(U p,U root) {
        U task=Word(Word(root+12)+16);
        Check(task && task!=root && Word(task+0x1c)==p);
        const char* name=reinterpret_cast<const char*>(Word(Word(Word(task)-4)+12)+8);
        std::string type=name;
        Check(type.find(".?AVPlatoon")==0);
        type=type.substr(11,type.find("Task@Moho@@")-11);
        if (type=="LandGuardBase" || type=="AirGuardBase" || type=="NavalGuardBase") type="GuardBase";
        if (type=="RogueNanite") Check(Word(task+0x48)==Bits(record.change ? 60.f:90.f));
        if (type=="TML" || type=="Artillery") type="Bombardment";
        std::printf(" %s %u %u %u",type.c_str(),Word(task+0x24),Word(root+0x24),Word(p+0x12c)>>24);
    }
    void FormPlan() {
        Call(0x949460,{0,P(item)},{P(&self)});
        Check(Size()==(record.scarce ? 1u:2u));
        if (record.scarce) {
            Check(!item[0x60/4]);
            std::printf(" denied");
        } else {
            U p=world.list[1],root=Word(p+0x100);
            Check(Word(p+0xf8)==P(item) && item[0x60/4]==1 && root);
            for (U i=0;i<record.count;++i) Check(Word(members[i].Obj()+0x888)==p);
            std::printf(" %u %u ",record.count,Word(root+0x40));
            platoontask::current=root;
            Check(!Call(0x9009e0,{0,root}));
            if (record.launch) Child(p,root);
        }
        for (U i=0;i<record.count;++i) Call(0x80f1d0,{0,P(world.army)},{members[i].Obj()});
    }
    ~Original() {
        for (U i=0;i<record.squads.size();++i) {
            auto& g=groups[i];
            stats32::Take(g.category);stats32::Take(g.role);stats32::Take(g.formation);
        }
        for (U addr:{P(spec)+8,P(spec)+0xb4,P(item)+8}) Call(0x4034a0,{0,addr});
        empty.Reset();
        ctx=nullptr;
    }
};
} // namespace skirmplans
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1083d40);
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107eb90);Call(0x107ed30);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    if (!skirmplans::Launch(argc,argv)) platoontask::Install(std::make_index_sequence<38>{});
    int result=skirmplans::Cases<skirmplans::Original>(argc,argv);
    Call(0x10b6650);
    return result;
}

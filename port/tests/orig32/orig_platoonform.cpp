#include "platoon.h"
#include "statvalues.h"
#include "../platoonform_fixture.h"
#include <memory>

namespace platoonform {
using namespace platoon32;
struct Original {
    static inline Original* current=nullptr;
    Trial t;
    World world;
    Platoon pool,dest;
    U bases[2][0xb0/4]{},bp[0x70/4]{},targets[4][0x60/4]{};
    struct Squad { stats32::Text category{}; int min,max; stats32::Text squad{},formation{}; };
    static_assert(sizeof(Squad)==0x5c);
    Squad groups[4]{};
    std::unique_ptr<unit32::Unit[]> units;
    std::string trace;

    static U __thiscall Parse(void* rules,category32::Category* result,const char* name) {
        auto mask=Trial::Mask(name);
        current->trace+=name;
        result->Init();result->helper=P(rules);
        for (U j=0;j<4;++j) if ((mask>>j)&1) result->Add(j+32);
        return P(result);
    }
    static U __thiscall Find(void*,stats32::Text* name) {
        current->trace+='['+std::string(name->c_str())+']';
        return current->t.Found() ? P(current->bp):0;
    }
    explicit Original(Trial trial) : t(trial),units(std::make_unique<unit32::Unit[]>(t.Count())) {
        current=this;
        world.sim.rules.vt[32]=P(reinterpret_cast<void*>(Find));
        world.sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        pool.Init(world,"ArmyPool","","");
        dest.Init(world,"","","");
        for (auto& base:bases) std::memcpy(base+0xa0/4,&center,sizeof center);
        bases[1][0xa4/4]=Bits(-0.f);
        for (U j=0;j<t.Groups();++j) {
            auto& group=groups[j];
            stats32::Init(group.category,t.Category(j));
            stats32::Init(group.squad,t.Squad(j));
            stats32::Init(group.formation,t.Formation(j));
            group.min=t.Min(j);group.max=t.Max(j);
        }
        bp[0x64/4]=P(groups);bp[0x68/4]=P(groups+t.Groups());
        for (U j=0;j<4;++j) targets[j][0x5c/4]=j+32;
        for (U j=0;j<t.Count();++j) {
            auto p=units[j].Obj();
            Word(p+0x198)=t.Id(j);Word(p+0x19c)=P(targets[t.Type(j)]);
            Word(p+0x1ac)=P(&world.sim);Word(p+0x1b0)=P(world.army);
            auto pos=t.Position(j);
            std::memcpy(reinterpret_cast<void*>(p+0xb0),&pos,sizeof pos);
            U s=t.State(j);
            Word(p+0x18c)=U(s==1)+(U(s==2)<<8);
            Word(p+0x1a8)=U(s==3)<<8;
            if (s==4) Word(p+0x318)=1<<14;
            if (t.Base(j)<2) Word(p+0x880)=P(bases[t.Base(j)]);
            Call(0x8421d0,{0,0,0,0,0,t.Source(j)},{pool.Obj(),p});
        }
    }
    ~Original() {
        for (U j=0;j<t.Groups();++j) {
            auto& g=groups[j];
            for (auto* s:{&g.category,&g.squad,&g.formation}) Call(0x4034a0,{0,P(s)});
        }
        current=nullptr;
    }
    bool CanForm() {
        return Call(0x841770,{0,P(pattern)},{pool.Obj(),Bits(center.x),Bits(center.y),Bits(center.z),Bits(t.Radius())})&255;
    }
    void Form() {
        Call(0x841b60,{0,P(pattern)},{pool.Obj(),dest.Obj(),Bits(center.x),Bits(center.y),Bits(center.z),Bits(t.Radius())});
    }
    void Dump() {
        std::printf("%s ",trace.c_str());
        for (auto* p:{&pool,&dest}) {
            Value((p->At(0x3c)-p->At(0x38))/4);
            for (U a=p->At(0x38);a<p->At(0x3c);a+=4) {
                U s=Word(a);
                Value(Word(s+0x28));std::printf("%s ",Text(s+0x2c));
                for (U i=Word(s+8);i<Word(s+12);i+=4) {
                    Check(Word(Word(i)-8+0x888)==p->Obj());
                    Value(Word(Word(i)+0x190));
                }
                std::printf("|");
            }
        }
    }
    void Sort() {
        auto v=SortInput(t);
        if (v.size()>1) {
            Sample value{};
            Call(0x841b30,{P(&value),v.back().id,0,0,0,0,Bits(v.back().distance)});
            Value(value.id); Value(Bits(value.distance));
            Value(Call(0x841b40,{P(&value),P(&v[1])}));
            Value(Call(0x841b40,{P(&v[1]),P(&value)}));
        }
        if (!v.empty()) Call(0x84a690,{},{P(v.data()),P(v.data()+v.size()),t.i%4,0});
        Sorted(v);
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107eb90);Call(0x107ed30);
    return platoonform::Cases<platoonform::Original>(argc,argv);
}

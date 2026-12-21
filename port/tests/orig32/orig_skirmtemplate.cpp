#include "skirm_setup.h"
#include "skirmish_types.h"
#include "../skirmtemplate_fixture.h"

namespace skirmtemplate {
using namespace aibrain32;
struct Original : bases32::World {
    Trial t;
    U active=0,rng[627]{},spec[0x7c/4]{},utility[0xb0/4]{},templates[0x34/4]{},task[0x58/4]{};
    U bp[N][0x160/4]{},vt[3][8]{},catalog[3][3]{},buildings[3][0x100/4]{};
    U rules[3][4]{};
    rulecatalog::Tree ids[3],instances;
    skirmish32::Condition conditions[2]{};
    stats32::Text baseGroups[5]{},itemGroups[N][5]{};
    static Original& Self() { return *static_cast<Original*>(current); }
    static U __thiscall LookupBase(void*,const stats32::Text* name) {
        Check(!std::strcmp(name->c_str(),"ai/preset-long-name"));
        return Self().t.Found() ? P(Self().spec):0;
    }
    template<unsigned K> static U __thiscall Catalog(void*) { return P(Self().catalog[K]); }
    static U __thiscall AsItem(void* self) { return P(self); }
    static U __thiscall Null(void*) { return 0; }
    static stats32::Text& String(U* p,U offset) { return *reinterpret_cast<stats32::Text*>(P(p)+offset); }
    category32::Category& Allowed() { return *reinterpret_cast<category32::Category*>(P(army)+0x198); }
    U Job(U i) { return Word(active+(i==0 ? 0x3c:i==1 ? 0x38:0x40)); }

    explicit Original(Trial trial) : t(trial) {
        blueprint32::Run(vm,"brain={}");
        brain.Attach(vm,"brain");
        Call(0x411510,{t.Seed(),0,P(rng)});
        sim.data[0x924/4]=P(rng);
        sim.data[0x8f0/4]=P(templates);
        sim.data[0x8f8/4]=P(utility);
        reinterpret_cast<unsigned char*>(utility)[0xaa]=t.Research();
        sim.rules.vt[0x94/4]=P(reinterpret_cast<void*>(LookupBase));
        sim.rules.vt[0x64/4]=P(reinterpret_cast<void*>(Catalog<0>));
        sim.rules.vt[0x68/4]=P(reinterpret_cast<void*>(Catalog<1>));
        sim.rules.vt[0x6c/4]=P(reinterpret_cast<void*>(Catalog<2>));
        Call(0x90b950,{},{P(templates),P(&sim)});
        Call(0x9278e0,{},{P(task)});
        task[0x18/4]=P(&brain);
        brain.At(0xd0)=P(task);
        strategy[0xac/4]=U(t.Difficulty());
        strategy[0xf0/4]=t.TargetCount();
        instances.Add("shared",reinterpret_cast<void*>(t.SharedCount()));
        instances.Finish(P(strategy)+0xe0);
        active=Call(0x9609d0,{0,P(baseId)},{P(strategy),Bits(64),Bits(3),Bits(72),Bits(60)});
        Check(active && active==Base(baseId));
        Allowed().Init();
        for (U j=0;j<3;++j) {
            auto* table=vt[j];
            for (U k=0;k<3;++k)
                table[5+k]=P(reinterpret_cast<void*>(j==k ? AsItem:Null));
            U ordinal=42+j*31;
            if (t.Allowed(j)) Allowed().Add(ordinal);
            buildings[j][0x5c/4]=ordinal;
            stats32::Text name{};
            stats32::Init(name,types[j]);
            Word(Call(0x90c770,{0,P(&name)},{P(templates)+0x24}))=P(buildings[j]);
            stats32::Take(name);
            Word(Job(j)+0x2c)&=~0x100u;
        }
        for (U j=0;j<2;++j) {
            skirmish32::Init(0,P(conditions+j));
            conditions[j].kind=61;
            conditions[j].flag=j;
        }
        for (U j=0;j<3;++j) {
            rules[j][1]=P(conditions+(j%2));
            rules[j][2]=rules[j][3]=P(conditions+2);
        }
        spec[0x60/4]=t.List();
        spec[0x64/4]=U(t.Limit());spec[0x68/4]=Bits(t.Target());
        for (U j=0;j<5;++j) stats32::Init(baseGroups[j],groups[j]);
        spec[0x70/4]=P(baseGroups);spec[0x74/4]=spec[0x78/4]=P(baseGroups+t.Count());
        for (U j=0;j<N;++j) {
            auto* p=bp[j];
            U role=j%3;
            p[0]=P(vt[role]);
            stats32::Init(String(p,8),t.Name(j).c_str());
            stats32::Init(String(p,0x78),t.Shared(j));
            stats32::Init(String(p,0xc8),t.Build(j));
            p[0x60/4]=U(t.Priority(j));p[0x6c/4]=U(t.Instances(j));
            p[0x74/4]=U(t.Required(j));
            for (U k=0;k<5;++k) stats32::Init(itemGroups[j][k],t.KeyGroup(j,k));
            p[0x98/4]=P(itemGroups[j]);p[0x9c/4]=p[0xa0/4]=P(itemGroups[j]+t.Kinds(j));
            p[0xa8/4]=P(rules);p[0xac/4]=p[0xb0/4]=P(rules+t.Conditions(j));
            p[0xe4/4]=t.IsStartup(j);
            ids[role].Add(t.Key(j),p);
        }
        for (U j=0;j<3;++j) {
            ids[j].Finish(P(catalog[j]));
            U copy[3]{};
            Check(Call(0x91ff30+16*j,{P(catalog[j]),0,0,0,P(copy)})==P(copy));
            Check(copy[2]==N/3 && copy[1]!=catalog[j][1]);
            const U cleanup[]{0x5bdfd0,0x5be280,0x5be530};
            Call(cleanup[j],{P(copy)});
        }
    }

    void Apply(bool startup) { Call(0x91f660,{0,P(path)},{active,U(startup)}); }
    void ShowBase() {
        Value(Word(active+0x48)==P(spec));Value(Word(active+0x9c));Value(Word(active+0x70));
        Value(strategy[0xf0/4]);Value((task[9]-task[8])/4);
    }
    void ShowManager(U i) {
        U job=Job(i),first=Word(job+0x20),end=Word(job+0x24);
        Value((Word(job+0x2c)>>8)&255);Value((end-first)/4);
        for (U p=first;p<end;p+=4) {
            U item=Word(p);
            Check(Word(item)==0x138b33c+0x24*i && Word(item+4)==P(&brain));
            std::printf("[%s %s]",Text(item+8),Text(item+0x24));
            Value(Word(item+0x40));Value(Word(item+0x44)&0xffff);
            for (U k=Word(item+0x50);k<Word(item+0x54);k+=16) {
                Value((Word(k+8)-Word(k+4))/4);
                for (U q=Word(k+4);q<Word(k+8);q+=4) Value(Word(q));
            }
            Value(Word(item+0x5c)); Value(Word(item+0x60));
        }
        U selected=Call(0x94d6c0,{0,job});
        Value(selected ? (Word(selected+0x48)-P(bp))/sizeof bp[0]:N);
        Value(rng[624]);
    }
    ~Original() {
        for (U i=0;i<3;++i) {
            auto job=Job(i);
            for (U p=Word(job+0x20);p<Word(job+0x24);p+=4) {
                Call(0x948290,{0,0,0,0,Word(p)});
                Call(0xbbc8a0,{},{Word(p)});
            }
            Word(job+0x24)=Word(job+0x20);
        }
        for (auto& v:baseGroups) stats32::Take(v);
        for (auto& row:itemGroups) for (auto& v:row) stats32::Take(v);
        for (auto& b:bp) for (auto k:{8,0x78,0xc8}) stats32::Take(String(b,k));
        for (auto& condition:conditions) Call(0x582720,{0,0,0,0,P(&condition)});
        Call(0x927960,{0,P(task)},{0});
        brain.At(0xd0)=0;
        Call(0x90b9f0,{},{P(templates)});
        Allowed().Reset();
    }
};
} // namespace skirmtemplate

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    bases32::Register();
    return skirmtemplate::Cases<skirmtemplate::Original>(argc,argv);
}
